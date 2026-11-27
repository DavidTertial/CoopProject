# Power BI Report — Build Guide

The pipeline exports a star schema to `powerbi/data/*.csv`. This guide turns it into a Power BI report.

> **Power BI Desktop is Windows-only.** On a Mac, use a UNB lab PC or a Windows VM (Parallels/UTM). Copy the `powerbi/` folder over after running `python run_pipeline.py`.

## Data model

```
                    dim_date (date_key)
                          │ 1:*
dim_carrier ─1:*─┐        │        ┌─*:1─ dim_location  (origin — ACTIVE)
                 ├── fact_shipments ┤
dim_freight_type ┤        │        └─*:1─ dim_location  (destination — INACTIVE)
dim_weather ─────┘
```

- **Grain:** one row per shipment
- **Surrogate keys** on every dimension; `dim_date` uses a `YYYYMMDD` key and covers every day of each year
- **Role-playing dimension:** `dim_location` is both origin (active relationship) and destination (inactive, switched on in DAX with `USERELATIONSHIP`)

## 1. Load the data (5 min)
1. **Home → Get Data → Text/CSV** and load all 6 files in `powerbi/data/`. Or use **Get Data → Folder** and split by file name.
2. In **Power Query**, check the types:
   - `dim_date[date]` = **Date**
   - `distance_km`, `weight_kg` = **Decimal**
   - All `*_key`, `delay_days`, `is_delayed`, `is_cross_border` = **Whole number**
3. **Close & Apply.**

## 2. Relationships (Model view)
Delete any relationships Power BI auto-detected, then drag to create:

| From (many) | To (one) | Active |
|---|---|---|
| `fact_shipments[date_key]` | `dim_date[date_key]` | ✅ |
| `fact_shipments[origin_location_key]` | `dim_location[location_key]` | ✅ |
| `fact_shipments[destination_location_key]` | `dim_location[location_key]` | ❌ inactive |
| `fact_shipments[carrier_key]` | `dim_carrier[carrier_key]` | ✅ |
| `fact_shipments[freight_type_key]` | `dim_freight_type[freight_type_key]` | ✅ |
| `fact_shipments[weather_key]` | `dim_weather[weather_key]` | ✅ |

Use cross-filter direction **Single** on all of them.

Then:
- Select `dim_date` → **Table tools → Mark as date table** → column `date`. Time-intelligence measures need this.
- `dim_date[month_name]` → **Sort by column** → `month`.
- `dim_date[day_name]` → **Sort by column** → `day_of_week`.
- Hide every `*_key` column in Report view (right-click → Hide), so report builders only see friendly fields.

## 3. Measures
**Home → Enter Data** → name the new table `_Measures` → Load. Then add each measure from [`measures.dax`](measures.dax) with **New measure** (paste one at a time).

Format them:
- `On-Time %`, `Network On-Time %`, `Cross-Border Share %` → Percentage, 1 decimal
- `(pts)` measures → Decimal, 1 decimal

## 4. Report pages

**Page 1 — Network Overview**
- Cards: Total Shipments, On-Time %, Avg Delay When Late (days), Tonnes Moved
- Line chart: `dim_date[year_month]` × On-Time % and On-Time % Rolling 3M
- Clustered bar: `dim_freight_type[freight_type]` × On-Time %
- Slicers: `dim_date[year]`, `dim_location[region]`, `dim_weather[weather_condition]`

**Page 2 — Carrier Scorecard**
- Table: `carrier_id`, Total Shipments, On-Time %, On-Time vs Network (pts), Carrier Rank, Avg Delay When Late
- Conditional formatting on *On-Time vs Network (pts)*: red below 0, green above 0
- Bar chart: carrier × On-Time vs Network (pts)

**Page 3 — Lanes & Seasonality**
- Matrix: rows `dim_location[region]` (origin), values Total Shipments, On-Time %, Inbound On-Time %
- Matrix: rows `weather_condition`, columns `dim_date[season]`, values On-Time %
- Card: Winter Penalty (pts)

Save as `powerbi/FreightAnalytics.pbix`. Then add screenshots to `docs/` and link them in the main README.

## 5. Check your numbers
With no filters applied, your report should match these (from the default dataset, `python data/generate_data.py`):

| Measure | Expected |
|---|---|
| Total Shipments | 4,950 |
| On-Time % | 62.0% |
| Avg Delay When Late (days) | 1.73 |
| Avg Distance (km) | 1,158 |
| Tonnes Moved | 50,148 |
| Cross-Border Share % | 11.2% |
| Winter Penalty (pts) | 20.7 |
| Best carrier (Rank 1) | CR-005 — 76.8% |
| Worst carrier | CR-010 — 32.3% (−29.7 pts vs network) |
| On-Time %, year 2025 | 63.2% (2024: 60.1%) |

If a number is off, the usual cause is a relationship pointing the wrong way, or `dim_date` not marked as a date table.
