# More raylib testing

Hopefully something that can compile across all platforms (gcc/clang/mingw)

...hopefully.

On a new PC: git submodule update --init

Assuming C23.

Linux:
- built with latest gcc
- requires gtk3 
Mac:
- built with latest clang (anything 17 or higher should do)
Windows:
- built with mingw-gcc (and g++)

------

The entire project is written by hand. An LLM was used to analyse / extract
data and as a search engine.

mmingkwai.tsv is pulled from mingkwai.atelier-anchor (which has been down for
ages) and processed by claude into a format suitable for the project.

