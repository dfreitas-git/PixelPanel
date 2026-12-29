# Editable diagram sources

The SVGs in ../images are embedded in the Markdown documentation and do
not require a diagram plugin in VSCode. The flow diagrams were generated
with Graphviz; the grid, reflected-path and subpixel examples are original
SVG geometry generated in Python.

To regenerate all SVGs from the authoritative source, run:

```sh
python3 docs/diagrams/generate.py
```

Install Python 3 and Graphviz (`dot`) first. The script emits the flow
diagrams' .dot files alongside itself, which can also be individually
previewed or edited with Graphviz tooling. If modifying a .dot file
directly, update the corresponding diagram definition inside generate.py
afterward so the next full regeneration does not overwrite the edit.
