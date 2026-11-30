<div align="center">



\# ✈️ Flight Deck Approach



\*\*An ILS landing challenge built with Unreal Engine 5.8 and C++\*\*



Fly the approach, fight the crosswind and put the jet down on the numbers.



!\[Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-0E1128?logo=unrealengine)

!\[C++](https://img.shields.io/badge/C%2B%2B-gameplay-00599C?logo=cplusplus)

!\[Platform](https://img.shields.io/badge/Platform-Windows-0078D6)



\### \[⬇ Download the game](https://github.com/SaulCamachoD/Flight\_Deck\_Approach\_/releases/latest)



!\[Final approach](Docs/Images/hero.png)



</div>



\## About



Flight Deck Approach is a single-player game about one thing: landing well.

The player follows the localizer and glideslope of an Instrument Landing

System (ILS), handles wind and rain, and receives a detailed landing report

scored out of 1000 points.



The flight model is force-based and tuned for playability rather than

real-aircraft accuracy.



!\[Final approach in motion](Docs/Images/approach.gif)



\## Highlights



\- \*\*Force-based flight model:\*\* lift, stall, parasitic and induced drag,

&#x20; thrust, gravity and side force

\- \*\*ILS simulation:\*\* localizer, 3° glideslope and distance to the runway

\- \*\*Dynamic wind:\*\* smooth gusts and direction changes using Perlin noise

\- \*\*Weather presets:\*\* calm, crosswind, gusty rain and random

\- \*\*Landing analysis:\*\* five scored categories and eight failure reasons

\- \*\*Flight instruments:\*\* custom C++/UMG HUD

\- \*\*Aircraft animation:\*\* control surfaces, landing gear, nozzles and flames

\- \*\*Procedural scenery:\*\* instanced city, airport buildings and runway lights

\- \*\*Complete game loop:\*\* menus, pause, retry and saved best score



\## Gallery



| Main menu | Crosswind |

|:---:|:---:|

| !\[Main menu](Docs/Images/menu.png) | !\[Crosswind](Docs/Images/crosswind.png) |

| \*\*Gusty rain\*\* | \*\*Landing report\*\* |

| !\[Gusty rain](Docs/Images/storm.png) | !\[Landing report](Docs/Images/report.png) |



\## Controls



| Key | Action |

|:---:|---|

| `W` / `S` | Nose down / nose up |

| `A` / `D` | Roll left / right |

| `R` / `F` | Increase / decrease throttle |

| `F` (hold, on the runway) | Brake |

| `G` | Landing gear |

| `P`, `Space` or `Esc` | Pause |



\## Scoring



| Category | Points | Full score | Zero points |

|---|:---:|---|---|

| ILS tracking | 300 | Centered on both needles | Full-scale deviation |

| Sink rate | 250 | Up to 200 fpm | 1000 fpm |

| Touchdown zone | 200 | Within 50 m of the aim point | 400 m away |

| Centerline | 150 | Within 2 m | 20 m away |

| Speed | 100 | 130 kt ± 10 | 30 kt off target |



Tracking is a time-weighted average, so samples are not biased by frame rate.



\## Architecture



```mermaid

flowchart LR

&#x20;   GM\[FDAGameMode] -->|configures| Wind\[WindSubsystem]

&#x20;   GM -->|applies| Mood\[WeatherMood]

&#x20;   Wind -->|air velocity| Pawn\[AircraftPawn]

&#x20;   TX\[ILSTransmitter] --> ILS\[ILSComponent]

&#x20;   Pawn --> ILS

&#x20;   Pawn -->|touchdown, crash, stop| Score\[LandingScoreComponent]

&#x20;   ILS -->|deviation| Score

&#x20;   ILS --> HUD\[FlightInstrumentWidget]

&#x20;   Pawn --> HUD

&#x20;   Pawn --> Anim\[AircraftAnimInstance]

&#x20;   Score -->|landing result| GM

&#x20;   GM --> Report\[LandingReportWidget]

&#x20;   GM --> Save\[FDASaveGame]

```



Core gameplay logic lives in C++. Blueprints are used for asset references,

tuning and presentation.



| System | Source |

|---|---|

| Flight model and touchdown | \[AircraftPawn.cpp](Source/FlightDeckApproach/Private/AircraftPawn.cpp) |

| ILS deviation | \[ILSComponent.cpp](Source/FlightDeckApproach/Private/ILSComponent.cpp) |

| Wind and gusts | \[WindSubsystem.cpp](Source/FlightDeckApproach/Private/WindSubsystem.cpp) |

| Landing score | \[LandingScoreComponent.cpp](Source/FlightDeckApproach/Private/LandingScoreComponent.cpp) |

| Game flow | \[FDAGameMode.cpp](Source/FlightDeckApproach/Private/FDAGameMode.cpp) |

| Procedural city | \[CityBlock.cpp](Source/FlightDeckApproach/Private/CityBlock.cpp) |



\## Technical decisions



\*\*ILS in runway space.\*\* The aircraft position is transformed into the

transmitter's local space. Localizer and glideslope then become two `atan2`

calculations, independent of runway orientation.



\*\*Wind as air velocity.\*\* Aerodynamic forces use velocity relative to the air,

so crosswind drift and gust response come from the same equations.



\*\*Decoupled scoring.\*\* The aircraft emits touchdown, crash and stop events.

The scoring component listens without the aircraft knowing the rules.



\*\*Instanced scenery.\*\* Repeated structures use Instanced Static Meshes. The

city uses a fixed random seed, so its layout is reproducible.



\## Play



1\. Download the latest ZIP from

&#x20;  \[Releases](https://github.com/SaulCamachoD/Flight\_Deck\_Approach\_/releases/latest).

2\. Extract it and run `FlightDeckApproach.exe`.

3\. Requires Windows and a DirectX 12 compatible GPU.



\## Open the project



1\. Clone the repository. Requires \*\*Unreal Engine 5.8\*\* and \*\*Visual Studio\*\*

&#x20;  with the C++ game development workload.

2\. Right-click `FlightDeckApproach.uproject` → \*\*Generate Visual Studio project files\*\*.

3\. Build the `FlightDeckApproachEditor` target and open the project.

4\. Open `Content/Main/Maps/MainMenu` and press \*\*Play\*\*.



```text

Source/FlightDeckApproach/   C++ gameplay code

Content/Main/                Maps, Blueprints, materials, audio and VFX

Content/UIResources/         Interface images

Content/VigilanteContent/    Third-party aircraft and effects

Config/                      Project settings

```



Third-party assets belong to their respective authors and are not licensed

for reuse.



\## Credits



\- \*\*Design and development:\*\* \*\*Saul Camacho\*\* · 

\- \*\*F/A-18 model and effects:\*\* Vigilante (https://www.fab.com/sellers/Vigilante)

\- \*\*Engine:\*\* Unreal Engine 5.8

\- \*\*Selected interface images:\*\* generated with Google Gemini



\### Audio



| Use | Sound | Author | License |

|---|---|---|---|

| Jet engine | \[Jet Engine-Close.wav](https://freesound.org/people/Cell31\_Sound\_Productions/sounds/661160/) | Cell31\_Sound\_Productions | \[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

| Wind | \[Gusty Wind](https://freesound.org/people/craigsmith/sounds/817189/) | craigsmith | \[CC0](https://creativecommons.org/publicdomain/zero/1.0/) |

| Rain | \[Heavy Rain on Window](https://freesound.org/people/BeaconStudio/sounds/866354/) | BeaconStudio | \[CC0](https://creativecommons.org/publicdomain/zero/1.0/) |

| Menu music | \[Suspense/Tension trap loop](https://freesound.org/people/User391915396/sounds/396765/) | User391915396 | \[CC0](https://creativecommons.org/publicdomain/zero/1.0/) |

| Crash | BOOM-LINK | BOOM-AUTHOR | BOOM-LICENSE |



\## Contact



\*\*Saul Camacho\*\* · \[GitHub](https://github.com/SaulCamachoD) · \[LinkedIn]https://www.linkedin.com/in/saulcamachogames/

\---



Original code © 2026 Saul Camacho. All rights reserved. Not affiliated with any

aircraft manufacturer or military organization.

