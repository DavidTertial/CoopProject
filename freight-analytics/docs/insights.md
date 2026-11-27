# Network Service Review — Findings for Operations

*Freight Analytics Platform · synthetic data, Jan 2024 – Oct 2026 · 4,950 shipments*

## Summary
On-time delivery is **62.0%**, and late shipments arrive **1.7 days late** on average. Three factors explain most of the gap: **carrier choice, winter weather and long-haul/cross-border lanes**. Carrier choice is the one operations can act on directly.

## Findings

**1. Carrier performance varies by 45 points.**
The best carrier (CR-005) is on time 76.8% of the time; the worst (CR-010) only 32.3%. The two weakest carriers (CR-010, CR-004) handle 13.7% of shipments but cause 20.8% of all delay-days.
→ If CR-010 performed at the network average, about **96 fewer shipments** would be late (~5% of all late shipments).

**2. Winter costs about 21 points of on-time performance.**
On-time drops from 66.8% (Mar–Nov) to 46.1% (Dec–Feb). Winter shipments in snow or ice are on time only **31.5%** of the time (531 shipments).
→ Build weather buffers into promised transit times for Dec–Feb, and send proactive customer notices when snow or ice is forecast.

**3. Long-haul and cross-border lanes underperform.**
- Shipments **from** the West are on time 45.5% of the time; **into** the Prairies, 48.9%. Atlantic, Quebec and Ontario are all 62–67%.
- Cross-border (US) shipments are on time 55.7%, vs 62.8% domestic. Customs dwell time is the likely cause.
→ Review scheduled transit days on lanes over 2,000 km, and consider adding a customs buffer day.

**4. Service type matters.**
Dedicated fleet 72.9% · Truckload 63.3% · LTL 62.3% · Residential 51.1%. Residential's last-mile complexity makes it the weakest service.

## Predictive model
A delay-risk model scores each shipment before it ships (hold-out ROC-AUC **0.715** vs 0.500 baseline). It flags **64%** of shipments that end up late, at 55% precision. Top drivers: carrier, weather, transit days, winter, freight type.
→ **Use:** a daily "at-risk shipments" list for dispatch, so they can re-assign carriers or warn customers before the delay happens.

## Recommended next steps
1. Hold quarterly carrier scorecard reviews, using **On-Time vs Network (pts)** as the KPI.
2. Use winter-adjusted transit-time standards for Dec–Feb.
3. Pilot the at-risk list on the Atlantic → Prairies lane (237 shipments, 45% on-time).

*Numbers are reproducible: `python run_pipeline.py` then `python sql/run_queries.py`. Power BI measures: `powerbi/measures.dax`.*
