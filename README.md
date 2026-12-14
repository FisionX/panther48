# Panther48 BSP Project

This project aims to teach firmware development with the use of the panther48 development
board, this project contains module examples with direct register access for the extensa
esp32 and RISCV.

# Documentation

Like most modern software, this project is meant to be browsed inside a GIT repository,
the readme markdown files will be opened automatically below like this README file.

## Coding rules

TODO: specify the folder structure `src/`, `include`, `priv_include`, `priv_src`, etc and how to
configure them in `CMakeLists.txt`.

This project does not use `else` statements, it uses explicit comparison `statement == false` instead of
`!statement`, the naming for each function or type has the format `<component>_<module>_<action>` eg:
for a function in the panther bsp module to turn on a led goes like `panther_led_on(led_idx)` this helps with
the redability of the code and makes it easy to track which file does the function comes from without relying on
the linter, also it's recommended to use helper static functions and keep them at the begining of the file.
