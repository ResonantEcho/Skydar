# Aircraft reference cards

RC4 matches the ADSB.lol aircraft field `t` to the local table in [specs.h](../device/main/specs.h). The type code is optional. A missing, invalid or unsupported type leaves the aircraft visible with its regular flight data. Never infer a model from a callsign. The lookup needs no extra requests.

## Interpretation

The card gives examples of manufacturer configurations for a model family. An ICAO designator can cover different engines, production years and weight limits. Passenger layouts and cargo conversions vary. Published maxima for seats, range, fuel and takeoff weight are independent limits that need not apply simultaneously. The C172 reference is the current Skyhawk example, not a claim about an older aircraft. N/A means this table has no verified value. TAS refers to true airspeed and GS to ground speed. Never substitute one for the other. The display cannot determine actual weight, fuel remaining, passenger load or power setting.

## Reference sources

| Codes | Manufacturer specifications |
| --- | --- |
| B737, B738, B739 | [Boeing 737 Next Generation](https://www.boeing.com/commercial/737ng), technical specifications, including the maximum passenger configuration in the 900 column |
| B38M, B39M | [Boeing 737 MAX](https://www.boeing.com/commercial/737max.html), models 8 and 9, including high-density seating |
| A319, A320, A321, A19N, A20N, A21N | [Airbus A320 family facts and figures, November 2025](https://www.airbus.com/sites/default/files/2025-11/Airbus-A320-Family-Facts-and-Figures-November-2025.pdf), family tables. A21N figures include the extended-range configuration. |
| A20N | [A320neo product page](https://www.aircraft.airbus.com/en/aircraft/a320-family/a320neo) takes precedence for the 3,400 NM range and 7,060 US gal capacity. |
| C172 | [Textron Aviation Skyhawk](https://cessna.txtav.com/en/piston/cessna-skyhawk) specifications, including pilot in the four occupants, usable fuel and max cruise in knots TAS |

## Maintenance

When adding types, verify the designator using the [FAA aircraft characteristics database](https://www.faa.gov/airports/engineering/aircraft_char_database), record the reference configuration and cite each manufacturer source. Keep jet thrust separate from piston engine horsepower. Test missing, malformed and unsupported type codes, card readability and selection after list refresh. The host UI test iterates the model catalog. The screen stays on the selected model reference during updates and refreshes traffic when the user returns to Radar.
