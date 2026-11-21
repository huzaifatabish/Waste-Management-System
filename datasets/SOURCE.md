# Dataset source

World Bank, "What a Waste 3.0 Global Database" (version 4, files updated 11 Mar 2026).
https://datacatalog.worldbank.org/search/dataset/0039597/what-a-waste-global-database
License: Creative Commons Attribution 4.0 (CC BY 4.0). Credit the World Bank in your report.

- raw/city.xlsx, raw/country.xlsx: original downloads
- raw/city_full.csv, raw/country_full.csv: full sheets converted to CSV
- waste_generation.csv: city,country,category,quantity_tons
  (tons/year = city total MSW x composition share; Plastic, Paper, Glass, Metal, Organic, E-waste)
- waste_composition.csv: one row per city, composition in percent (blank = not reported)
- recycling_statistics.csv: one row per country, treatment shares in percent (blank = not reported)

Commas were removed from names so a simple getline(ss, field, ',') parser works.
