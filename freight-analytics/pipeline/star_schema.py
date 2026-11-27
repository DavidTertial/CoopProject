"""
pipeline/star_schema.py
Dimensional (star schema) model of the cleaned shipment data — the shape a
Power BI semantic model expects.

Grain of the fact table: one row per shipment.

    fact_shipments ── dim_date           (ship date)
                   ├─ dim_location       (origin)       } role-playing
                   ├─ dim_location       (destination)  } dimension
                   ├─ dim_carrier
                   ├─ dim_freight_type
                   └─ dim_weather

Dimensions use integer surrogate keys; dim_date uses a YYYYMMDD smart key
and covers every calendar day in range (needed for DAX time intelligence).
"""

from __future__ import annotations

import pandas as pd

from pipeline.transform import REGION_MAP

US_STATES = {"ME", "MA"}


def _simple_dim(values: pd.Series, col: str, key: str) -> pd.DataFrame:
    dim = pd.DataFrame({col: sorted(values.dropna().unique())})
    dim.insert(0, key, range(1, len(dim) + 1))
    return dim


def build_dim_date(df: pd.DataFrame) -> pd.DataFrame:
    start = pd.Timestamp(df["ship_date"].min()).replace(month=1, day=1)
    end = pd.Timestamp(df["ship_date"].max()).replace(month=12, day=31)
    d = pd.DataFrame({"date": pd.date_range(start, end, freq="D")})
    d["date_key"]     = d["date"].dt.strftime("%Y%m%d").astype(int)
    d["year"]         = d["date"].dt.year
    d["quarter"]      = "Q" + d["date"].dt.quarter.astype(str)
    d["month"]        = d["date"].dt.month
    d["month_name"]   = d["date"].dt.strftime("%b")
    d["year_month"]   = d["date"].dt.strftime("%Y-%m")
    d["day_of_week"]  = d["date"].dt.dayofweek + 1          # 1 = Mon
    d["day_name"]     = d["date"].dt.strftime("%a")
    d["is_weekend"]   = (d["day_of_week"] >= 6).astype(int)
    d["season"]       = d["month"].map(lambda m: "Winter" if m in (12, 1, 2) else
                                                 "Spring" if m in (3, 4, 5) else
                                                 "Summer" if m in (6, 7, 8) else "Fall")
    d["is_winter"]    = (d["season"] == "Winter").astype(int)
    d["date"]         = d["date"].dt.strftime("%Y-%m-%d")
    return d[["date_key", "date", "year", "quarter", "month", "month_name", "year_month",
              "day_of_week", "day_name", "is_weekend", "season", "is_winter"]]


def build_dim_location(df: pd.DataFrame) -> pd.DataFrame:
    cities = pd.concat([df["origin_city"], df["destination_city"]])
    dim = _simple_dim(cities, "city", "location_key")
    dim["province_state"] = dim["city"].str.split(", ").str[1]
    dim["country"]        = dim["province_state"].map(lambda p: "USA" if p in US_STATES else "Canada")
    dim["region"]         = dim["city"].map(REGION_MAP)
    return dim


def build_star_schema(df: pd.DataFrame) -> dict[str, pd.DataFrame]:
    """Return {table_name: DataFrame} for the fact table and all dimensions."""
    dim_date         = build_dim_date(df)
    dim_location     = build_dim_location(df)
    dim_carrier      = _simple_dim(df["carrier_id"], "carrier_id", "carrier_key")
    dim_freight_type = _simple_dim(df["freight_type"], "freight_type", "freight_type_key")
    dim_weather      = _simple_dim(df["weather_condition"], "weather_condition", "weather_key")

    loc = dim_location[["location_key", "city"]]
    fact = (
        df.assign(date_key=pd.to_datetime(df["ship_date"]).dt.strftime("%Y%m%d").astype(int))
        .merge(loc.rename(columns={"city": "origin_city", "location_key": "origin_location_key"}),
               on="origin_city", how="left")
        .merge(loc.rename(columns={"city": "destination_city", "location_key": "destination_location_key"}),
               on="destination_city", how="left")
        .merge(dim_carrier, on="carrier_id", how="left")
        .merge(dim_freight_type, on="freight_type", how="left")
        .merge(dim_weather, on="weather_condition", how="left")
    )
    fact = fact[[
        "shipment_id",                                    # degenerate dimension
        "date_key", "origin_location_key", "destination_location_key",
        "carrier_key", "freight_type_key", "weather_key",
        "distance_km", "weight_kg", "scheduled_days", "delay_days",
        "is_delayed", "is_cross_border",
    ]]

    key_cols = [c for c in fact.columns if c.endswith("_key")]
    if fact[key_cols].isna().any().any():
        raise ValueError("Star schema: unmatched dimension keys in fact_shipments")

    return {
        "fact_shipments":   fact,
        "dim_date":         dim_date,
        "dim_location":     dim_location,
        "dim_carrier":      dim_carrier,
        "dim_freight_type": dim_freight_type,
        "dim_weather":      dim_weather,
    }
