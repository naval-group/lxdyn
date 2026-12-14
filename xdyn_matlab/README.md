# xdyn_matlab

A MATLAB toolbox for xdyn: run a simulation, load its HDF5 results, and plot or animate them.

| Function | Does |
|---|---|
| `xdyn_run` | runs xdyn on YAML inputs, and loads the results |
| `xdyn_loadResultsFromHdf5File` | loads an HDF5 output |
| `xdyn_plotPositions`, `xdyn_plotVelocities`, `xdyn_plotStates` | plots |
| `xdyn_animate3d` | animates the ship's mesh |
| `xdyn_postProcess` | the plots and animation of one run |
| `xdyn_demos` | runs the tutorials |

`xdyn_run` expects the xdyn executable in `bin/` beside this folder. Nothing in this repository's CI runs the toolbox.
