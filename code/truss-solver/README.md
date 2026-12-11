# Truss and Beam Analyzer (MATLAB)

A 2D truss and frame solver with failure prediction. It started as the EK301 truss design project (Spring 2026, group lab). I rewrote it from scratch on my own afterward and kept extending it.

## What it does
- Takes a structure (joints, members, supports, point and distributed loads, cross-sections, materials, units) described in the `design()` function at the bottom of the file.
- Solves member forces and support reactions with either the **method of joints** (statically determinate trusses) or the **direct stiffness method** (any stable structure, including indeterminate ones, with joint displacements).
- Finds the load factor at which each member fails: tensile strength for tension, Euler or Johnson buckling for compression (or a calibrated fit `P = A * L^alpha` from test data), and combined axial and bending stress for frame members.
- Reports the critical members, the loads at failure, member deformations, and support reactions with an equilibrium check.
- Plots the structure (tension and compression colors, supports, loads, critical members), shear and moment diagrams, and deformed shapes.

## How to run
1. Open `TrussBeam_Analyzer.m` in MATLAB.
2. Edit `design()` at the bottom to describe your structure. Set `model.solverMode` (`"joints"` or `"stiffness"`) and `model.bucklingMode` (`"theoretical"` or `"calibrated"`).
3. Run the script. Results print to the command window and the figures open.

Tension is positive and compression is negative. Forces and lengths use `model.units`; material values in `design()` are entered in psi and converted automatically.

## Authorship
Original EK301 version written with teammates. This version is my own rewrite and extension.
