# cmake-sfml-project

MiniCAD is a small 2D drawing application built with SFML.

## Drawing

- Choose **Line**, **Circle**, **Ellipse**, or **Rect** from the toolbar, then click two points in the canvas. For a circle, the first point is its center and the second sets its radius.
- Choose **Poly**, click at least three vertices, then press **Enter** to finish the polygon.
- Use **Select** to select and drag a shape. **Fill** toggles filling for a selected polygon.
- **Undo**, **Redo**, **Save**, **Load**, and **Clear** are available on the toolbar. Save and Load use `drawing.cad` in the working directory.
- **ClipBox** lets you define a clipping rectangle; **Clip** toggles clipping on or off.

Keyboard shortcuts: `0`-`6` select tools, `Ctrl+Z`/`Ctrl+Y` undo/redo, `Ctrl+S`/`Ctrl+O` save/load, `Escape` cancels a draft, and `Delete` removes the selected shape.
