# Validation

Simulations of one test ship, Anthineas, to compare against its 1/11-scale tank tests at ECN and against the SOS simulator. Nothing runs them automatically: the measurements are in each case's spreadsheet, and the comparison is done by hand.

| Case | What is compared |
|---|---|
| [`AccelerationDeceleration/`](AccelerationDeceleration/) | forward speed from rest at full propulsion, and as it decays with the propulsion cut |
| [`Extinctions_essais/`](Extinctions_essais/) | roll and pitch decay, against the tank tests |
| [`Extinctions_simu/`](Extinctions_simu/) | roll, pitch and heave decay, against SOS |
| [`Giration/`](Giration/) | turning circles at three rudder angles and three propeller speeds, against SOS |
| [`houlePointFixe/`](houlePointFixe/) | roll, pitch and heave amplitudes in regular beam waves, against the tank tests |

Every case reads the hull in `test_ship.stl`. `test_ship.hdb` is the ship's hydrodynamic database from AQUA+, kept as the reference for its coefficients; no case reads it.

To run a case, enter its folder, where `simu.sh` or `simu.bat` holds its xdyn commands.
