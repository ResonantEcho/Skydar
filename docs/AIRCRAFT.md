# Aircraft reference cards

Radar and Spotlight resolve the provider's optional aircraft type field (`t`) offline. Skydar normalizes ASCII lowercase letters before validating a maximum of four alphanumeric characters. It checks the 29 [reference cards](../device/main/specs.h) and then 137 [name-only entries](../device/main/type_names.h). Type designators describe families. Never infer a flight's exact variant, engine, operator or other missing data. See the [FAA designator reference](https://www.faa.gov/documentLibrary/media/Order/2024-04-29_FAA_Order_JO_7360.1J_Aircraft_Type_Designators--post.pdf).

B752 displays Boeing 757-200 and C750 displays Cessna Citation X. Unrecognized codes show Unknown model. Missing or invalid values show Model unavailable. Spotlight retains valid codes for identification. The traffic board displays the name below each callsign. Model specs remains available only for detailed cards. Add new labels in ASCII sort order. The settings test checks all names for sort order, collisions with detailed cards, lookup and fit.

## Spotlight

[readsb JSON field definitions](https://github.com/wiedehopf/readsb/blob/dev/README-json.md). Read registration from r, category from the emitter category, and military designation only from bit zero of dbFlags. Do not infer military service from speed, aircraft type or callsign. Missing or ambiguous identities cannot silently select another track. Climb rates are reported feet per minute, never calculated from a stored path.

## Interpretation

The card gives examples of manufacturer configurations for a model family. An ICAO designator can cover different engines, production years and weight limits. Passenger layouts and cargo conversions vary. Published maxima for seats, range and takeoff weight are independent limits that need not apply simultaneously. The C172 reference describes the current Skyhawk. An engine family is a manufacturer example, never a live identification of the installed engine or its power setting.

The original 12 entries supplied only two fuel capacities and one maximum cruise speed, so those fields were removed. The full-width engine row names engine families or options. The live ground speed remains in mph. The table converts published metres to feet (0.3048 m per foot), metric tonnes to pounds (0.45359237 kg per pound, rounded to the nearest hundred pounds), and nautical miles to statute miles (1852 / 1609.344, rounded to the nearest mile). Skyhawk dimensions use Textron's feet and inches directly.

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

## RC19 military reference catalog

RC19 has 29 detailed codes and 137 name-only entries. Seventeen codes refer to military families, including three Hornet designators. The cards describe example variants. A model can have different missions, crews, engines and configurations. Crew, troop capacity and passenger capacity have distinct labels. Combat radius, ferry range and loaded range are separate measures. No equipment, personnel or cargo count is observed.

The emitter category may be absent even when the provider identifies the model. Spotlight now falls back to a role or generic aircraft caption. The static top views in airframe.h are original aircraft-family schematics with simplified geometry, shared between the two detail pages. They do not represent exact dimensions, rotor blade counts, specific registrations or live heading. Use Track for direction. An unrecognized code gets a generic illustration and no invented specifications. A missing military flag does not establish civilian status.

### Transports and tankers

* C17 uses the [Air Force C-17 Globemaster III](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/1529726/c-17-globemaster-iii/) data. The card shows the approximate unrefueled range at 164,900 lb payload, converted from 2,400 nautical miles. Troop capacity is independent of that load example.
* C5M uses the [Air Force C-5M Super Galaxy](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/104492/c-5m-super-galaxy/) with a 120,000 lb load.
* C130 and C30J use the H and short-body J examples in the [Air Force Hercules reference](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/1555054/c-130-hercules/). Each range uses the corresponding maximum normal payload.
* K35R uses the ferry configuration in the [Air Force Stratotanker reference](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/977523/kc-135-stratotanker/).
* K46A uses [Air Mobility Command Pegasus](https://www.amc.af.mil/About-Us/Fact-Sheets/Display/Article/1738527/kc-46a-pegasus/) published passenger and range figures.
### Fighter aircraft

Use the [FAA type designators](https://www.faa.gov/documentLibrary/media/Order/FAA_Order_JO_7360.1K_Aircraft_Type_Designators.pdf) for families. Preserve the [legacy F18 code](https://www.faa.gov/air_traffic/publications/atpubs/cnt/5-2-F.htm). F18H distinguishes Hornets, while F18S includes Super Hornets and Growlers. The generic F18 card uses an F/A-18C example. Crew figures describe the named variant only.

- [USAF F-15](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/104501/f-15-eagle/source/f-15-eagle/) uses the C model with conformal tanks and three external tanks.
- [USAF F-16](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/104505/f-16-fighting-falcon/) uses the single-seat C model.
- [US Navy Hornet and Super Hornet](https://www.navy.mil/Resources/Fact-Files/Display-FactFiles/Article/2383479/fa-18a-d-hornet-and-fa-18ef-super-hornet-strike-fighter/) uses the C and E models. Ferry figures of 1,546 and 1,660 nautical miles convert to 1,779 and 1,910 statute miles using 1852 / 1609.344. Each example includes three external tanks and two AIM-9s.
- [USAF F-22](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/104506/f-22-raptor/) uses two external wing tanks.
- [USAF F-35A](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/478441/f-35a-lightning-ii-conventional-takeoff-and-landing-variant/sf2589626/f-35a-lightning-ii/) lists a 70,000-pound weight class and internal-fuel range. The [Air Force describes the single seat](https://www.af.mil/News/Article-Display/Article/110290/f-35-newest-fighter-much-more-than-just-stealthy-plane/).

USAF ranges use the published statute-mile figures. A trailing plus indicates a published lower bound. Dimensions in feet and inches are rounded to tenths of a foot after dividing inches by 12.

### Rotorcraft reference configurations

FAA designators for the [helicopter families](https://www.faa.gov/air_traffic/publications/atpubs/cnt/5-2-H.htm) and [V22 tiltrotor](https://www.faa.gov/documentLibrary/media/Order/2023-03-24_Order_JO_7360.1H_Aircraft_Type_Designators_FINAL_SIGNED.pdf#page=125) do not identify an exact variant. Rotor diameter refers to one rotor. Published maximum gross weights depend on configuration. Convert inches to feet by dividing by 12 and round dimensions to the nearest tenth of a foot. Convert nautical miles to statute miles using 1852 / 1609.344 and round to the nearest mile. A radius describes an outbound distance with provision for a return.

* H47 uses the [Boeing CH-47F Block II](https://www.boeing.com/defense/military-rotorcraft/h-47-chinook.html) with an operating length of 98 ft 10.7 in, 165 nmi mission radius and [Army CH-47F crew](https://www.army.mil/article/137584/ch_47_chinook_helicopter).
* H60 uses the [Sikorsky UH-60M](https://www.lockheedmartin.com/content/dam/lockheed-martin/rms/documents/black-hawk/26-09010_UH-60M_Brochure_10.6.26.pdf#page=8) and [Army handbook](https://asc.army.mil/docs/wsh2/2020-2021-wsh.pdf#page=106) with 276 nmi maximum cruise range and the standard utility weight limit.
* H64 uses [Boeing AH-64E dimensions and crew](https://www.boeing.com/defense/military-rotorcraft/ah-64-apache), [Army AH-64E gross weight and 260 nmi family range](https://www.army.mil/article/137579/ah_64e_apache_attack_helicopter) and [Army engine reference](https://odin.t2com.army.mil/WEG/Asset/b504264e2b050a081bc37259c6cc8e01).
* V22 uses the [Air Force CV-22](https://www.af.mil/About-Us/Fact-Sheets/Display/Article/104531/cv-22-osprey/) with 57 ft 4 in length, self-deployment gross weight and 500 nmi combat radius with one auxiliary tank. Vertical takeoff gross weight is lower.
