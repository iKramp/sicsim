simulator for SIC/XE

No run.sh because many libraries need to be installed which depends on the distro (may not work on windows at all)
If you have nix, run with `nix develop`, otherwise install dependencies in flake.nix in the buildInputs array (not everything is needed),
and download the source codes of imgui and glfw somewhere. Set environment variables `IMGUI_DIR` and `GLFW_DIR` to the paths of the source codes
Once the environment is set up, run `make && ./build/sicsim`
`sicsim file_path` will load the path, but it can also be loaded in the gui

Added a custom DEBUG_INFO record to the obj file

| field | columns | description |
|-------|---------|-------------|
| type  | 1       | `B`        |
| address | 2-7   | address of the symbol |
| type    | 8     | `C` for code, `B` for byte, `W` for word, `F` for float |
| symbol  | 15-20 | symbol name |
| count   | 9-14  | number of symbols - ignored for code |


