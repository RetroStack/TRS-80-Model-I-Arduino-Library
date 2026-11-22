# Render Target Examples

A render target is a surface the UI is drawn to. `M1Shield.begin()` registers the display panel as target 0. A sketch can register more: a second panel with `M1Shield.addDisplay()`, or a class of its own derived from `RenderTarget`, such as the serial mirror both sketches here use.

Screens do not change for this. Whenever something is drawn, the drawing runs once for each enabled target, and during that run `M1Shield.getGFX()`, `getScreenWidth()`, `getScreenHeight()` and `convertColor()` answer for the target being drawn. Each target therefore gets the header, footer and rows that fit its own size.

What is decided outside such a run follows target 0, whether it is enabled or not: where a console breaks its lines and pages, for one. Drawing that a sketch does on its own, outside a screen, reaches only target 0 unless it is wrapped in `M1Shield.renderAll()`.

## Sketches

| Sketch | What it shows |
| --- | --- |
| [SimpleRenderTargets](SimpleRenderTargets/README.md) | The panel and a second target that prints every frame to the Serial Monitor. |
| [ComprehensiveRenderTargets](ComprehensiveRenderTargets/README.md) | A screen that lists the targets and switches them on and off, with a mirror that prints at most every five seconds and the code for a second panel. |

## See Also

- [RenderTarget reference](../../../docs/RenderTarget.md)
- [RenderManager reference](../../../docs/RenderManager.md)
- [DisplayRenderTarget reference](../../../docs/DisplayRenderTarget.md)
- [M1Shield reference](../../../docs/M1Shield.md): `addDisplay()` and `renderAll()`
- [UI examples](../README.md)
