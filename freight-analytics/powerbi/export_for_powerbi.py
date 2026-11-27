"""
powerbi/export_for_powerbi.py
Export the star schema from data/freight.db to CSVs Power BI can import
(Get Data -> Folder or Text/CSV). Runs automatically at the end of run_pipeline.py.

    python powerbi/export_for_powerbi.py
"""

from __future__ import annotations

import os
import sqlite3

import pandas as pd

HERE = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.path.join(HERE, "..", "data", "freight.db")
OUT_DIR = os.path.join(HERE, "data")
STAR_TABLES = ["fact_shipments", "dim_date", "dim_location",
               "dim_carrier", "dim_freight_type", "dim_weather"]


def export(db_path: str = DB_PATH, out_dir: str = OUT_DIR) -> list[str]:
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    with sqlite3.connect(db_path) as conn:
        for table in STAR_TABLES:
            path = os.path.join(out_dir, f"{table}.csv")
            pd.read_sql(f"SELECT * FROM {table}", conn).to_csv(path, index=False)
            paths.append(path)
    print(f"[powerbi] Exported {len(paths)} tables -> {os.path.abspath(out_dir)}")
    return paths


if __name__ == "__main__":
    export()
