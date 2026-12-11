# Interactive 2D/3D City & Traffic Scene

University project — 5-member team. One complete C/C++ OpenGL + GLUT program,
plus a live web version (Three.js port) hosted on Vercel.

## Files

| File | What it is |
|---|---|
| `city_traffic.cpp` | The real project — single-file C/C++ OpenGL + GLUT program |
| `web/index.html` | Live web demo — same scene, same controls (Three.js / WebGL) |

## The C++ program

### Build & run

Linux (needs freeglut):

```bash
g++ city_traffic.cpp -o city_traffic -lglut -lGLU -lGL
./city_traffic
```

Windows (MinGW + freeglut):

```bash
g++ city_traffic.cpp -o city_traffic.exe -lfreeglut -lglu32 -lopengl32
```

macOS:

```bash
g++ city_traffic.cpp -o city_traffic -framework OpenGL -framework GLUT
```

### What's inside (all requirements covered)

- **GLUT & OpenGL setup** — `glutInit`, `glutInitWindowSize(800, 600)`,
  `glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH)`, `glClearColor`,
  `glEnable(GL_DEPTH_TEST)`, `reshape()` with `glViewport` + `glFrustum`,
  `glutDisplayFunc`, `glutTimerFunc` (~60 fps), `glutSwapBuffers`.
- **Scene & primitives** — road, sidewalks and dashed lane lines
  (`GL_QUADS`, `GL_LINES`); buildings with windows and trees
  (`GL_QUADS`, `GL_TRIANGLES`); two moving vehicles
  (`glPushMatrix` / `glTranslatef` / `glPopMatrix`); traffic signal post
  with Red / Yellow / Green lights; `incrementalLine(x0, y0, x1, y1)` using
  `GL_POINTS` implementing `y(i+1) = y(i) + m` (DDA scan-conversion),
  used for the dashed centre lines.
- **Colour & controls** — `glColor3ub()` and `glColor3f()` throughout.
  Keyboard: `1` Red (vehicles stop), `2` Yellow (slow + stop at the line),
  `3` Green (vehicles move), `p` / Space pause-resume, `d` day, `n` night,
  `q` / ESC quit. A HUD shows the signal, car state and the key list.

### Team map (sections in the file)

| Member | Owns |
|---|---|
| 1 | Setup: `main()`, `reshape()`, `timer()`, `display()` |
| 2 | Road: `drawRoad()`, `incrementalLine()` |
| 3 | City: `drawBuildings()`, `drawTrees()`, `drawBox()` |
| 4 | Traffic: `drawVehicles()`, `drawTrafficLight()`, `moveCar1/2()` |
| 5 | Interaction: `keyboard()`, day/night, `drawHUD()` |

### Traffic logic

Cars drive at full speed on green. On red/yellow they slow down within
6 units of the stop line and hold exactly on it; a car already past the
line keeps going. Cars wrap around at the ends of the road.

## The live web version

Native GLUT cannot run in a browser, so `web/index.html` is a faithful
Three.js (WebGL) port: same roads, buildings, trees, cars, traffic light,
day/night, and the **same keyboard controls** (`1/2/3`, `P`/Space, `D/N`,
`Q`) — plus on-screen buttons and drag-to-orbit camera. It is deployed
as a static site on Vercel.

## Verification notes

- The C++ file was syntax-checked on this machine with stub GL/GLUT
  headers (the VM has no freeglut dev package). Run the build command
  above on a machine with freeglut installed to produce the binary.
- The web version was verified by loading it in a browser: scene renders,
  cars move, signal buttons and keyboard controls work, day/night toggles.
