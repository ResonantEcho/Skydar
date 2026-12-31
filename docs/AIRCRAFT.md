# Aircraft reference cards

Radar and Spotlight resolve the provider's optional aircraft type field (`t`) offline. RC12 normalizes ASCII lowercase letters before validating a maximum of four alphanumeric characters. It checks the 12 [reference cards](../device/main/specs.h) and then 148 [name-only entries](../device/main/type_names.h). Type designators describe families. Never infer a flight's exact variant, engine, operator or other missing data. See the [FAA designator reference](https://www.faa.gov/documentLibrary/media/Order/2024-04-29_FAA_Order_JO_7360.1J_Aircraft_Type_Designators--post.pdf).

B752 displays Boeing 757-200 and C750 displays Cessna Citation X. Unrecognized codes show Unknown model. Missing or invalid values show Model unavailable. Spotlight retains valid codes for identification. The traffic board displays the name below each callsign. Model specs remains available only for detailed cards. Add new labels in ASCII sort order. The settings test checks all names for sort order, collisions with detailed cards, lookup and fit.

## Spotlight

[readsb JSON field definitions](https://github.com/wiedehopf/readsb/blob/dev/README-json.md). Read registration from r, category from the emitter category, and military designation only from bit zero of dbFlags. Do not infer military service from speed, aircraft type or callsign. Missing or ambiguous identities cannot silently select another track. Climb rates are reported feet per minute, never calculated from a stored path.

## Interpretation

The card gives examples of manufacturer configurations for a model family. An ICAO designator can cover different engines, production years and weight limits. Passenger layouts and cargo conversions vary. Published maxima for seats, range and takeoff weight are independent limits that need not apply simultaneously. The C172 reference describes the current Skyhawk. An engine family is a manufacturer example, never a live identification of the installed engine or its power setting.

The previous 12 entries supplied only two fuel capacities and one maximum cruise speed, so those fields were removed. The full-width engine row names engine families or options. The live ground speed remains in mph. The table converts published metres to feet (0.3048 m per foot), metric tonnes to pounds (0.45359237 kg per pound, rounded to the nearest hundred pounds), and nautical miles to statute miles (1852 / 1609.344, rounded to the nearest mile). Skyhawk dimensions use Textron's feet and inches directly.

## Reference sources

| Codes | Manufacturer specifications |
| --- | --- |
| B737, B738, B739 | [Boeing 737 Next Generation](https://www.boeing.com/commercial/737ng), technical specifications, including the maximum passenger configuration in the 900 column |
| B38M, B39M | [Boeing 737 MAX](https://www.boeing.com/commercial/737max.html), models 8 and 9, including high-density seating |
| A319, A320, A321, A19N, A20N, A21N | [Airbus A320 family facts and figures, November 2025](https://www.airbus.com/sites/default/files/2025-11/Airbus-A320-Family-Facts-and-Figures-November-2025.pdf), family tables. A21N figures include the extended-range configuration. |
| A20N | [A320neo product page](https://www.aircraft.airbus.com/en/aircraft/a320-family/a320neo) takes precedence for the 3,400 NM range. |
| C172 | [Textron Aviation Skyhawk](https://cessna.txtav.com/en/piston/cessna-skyhawk) specifications, including pilot in the four occupants, [engine, power and dimensions](https://cessna.txtav.com/-/media/cessna/files/product-cards/piston/skyhawk_product_card.ashx) |

## Engine references

- [Airbus A320 family FAQ](https://www.airbus.com/en/products-services/commercial-aircraft/passenger-aircraft/a320-family) identifies CFM56 and IAE V2500 families for the original generation. [Airbus A320neo engine choices](https://build.airbus.com/2-template-a320neo/) identifies CFM LEAP-1A and Pratt & Whitney PW1100G-JM.
- Boeing’s technical specifications above identify the NG and MAX powerplants. [CFM fleet statistics](https://www.cfmaeroengines.com/fleet-statistics) distinguish the LEAP-1A from the MAX’s LEAP-1B.

## Maintenance

When adding types, verify the designator using the [FAA aircraft characteristics database](https://www.faa.gov/airports/engineering/aircraft_char_database), record the reference configuration and cite each manufacturer source. Keep jet thrust separate from piston engine horsepower. Test missing, malformed and unsupported type codes, card readability and selection after list refresh. The host UI test iterates the model catalog. The screen stays on the selected model reference during updates and refreshes traffic when the user returns to Radar.

## Route feasibility, December 31, 2026

RC14 has no route service. [ADSB.lol](https://github.com/adsblol/api) describes its routes as plausible. Check current endpoint availability, quotas and redistribution terms before integrating it. [adsbdb](https://github.com/mrjackwills/adsbdb) documents callsign queries, but the route data carries separate restrictions. Do not bundle or republish that database.

Candidate design for More Info: query only the selected flight with a real reported callsign, retain identity and callsign together, discard responses after selection changes, and label inferred results as possible routes. Keep registration or hex fallback identifiers out of the lookup. Show unavailable on ambiguity, expiry or network failure. Never infer destinations from headings alone or treat a planned airport as an actual landing. Keep the traffic worker and quotas independent.
