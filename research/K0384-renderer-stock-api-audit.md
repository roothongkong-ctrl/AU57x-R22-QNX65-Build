# K0384 stock renderer API audit — local real-ROM checks
ROM SHA256: 7fcf2b60dae18be61d3550befb0ac4f5502f9d023ada623c940c8d1c730ca4da.

Fifteen checks passed on the retained original decoded lsd.jxe ROM, using Python ThreadPoolExecutor(max_workers=20). Nine exact call operands were resolved against the owning class constant pool, and six independent screen constructor literals were checked against the dispatch mapping. This is static analysis, not execution of the proprietary graphics engine.

| Class/method | Actual ROM call offset | Resolved call |
|---|---|---|
| ScreenWidget.render | 0x91a15c | RedrawContext.setCompositeID(I)I |
| AbstractWidget.managePaint | 0x938f5d | AbstractWidget.render |
| AbstractWidget.managePaint | 0x938f98 | ArrayList.get(I) |
| AbstractWidget.managePaint | 0x938fab | AbstractWidget.managePaint |
| AbstractWidget.add | 0x938855 | ArrayList.add |
| DecoratorWidget.a(String) | 0x9466bc | Graphics.createBitmap(ILjava/lang/String;Z) |
| DecoratorWidget.render | 0x9464c0 | Composite.addDrawable(Drawable,I)Z |
| DecoratorWidget.b() | 0x94621d | Graphics.destroyDrawable |
| HWGManager.loadBitmap | 0x9220db | Graphics.createBitmap(ILjava/lang/String;Z) |

| Screen ID | Factory method | Constructor offset |
|---|---|---|
| 20109 | cdaMainNoSubtitle | 0xfcf144 |
| 20115 | mediaMvExtA2DP10 | 0xfd3388 |
| 20165 | mediaMvDdtCoverFlow | 0xfea703 |
| 20204 | cdaMain | 0xf82d66 |
| 20217 | mediaMvAuxMain | 0xf94c65 |
| 20290 | mediaMvDdtCoverFlowList | 0xfeb3ce |

ScreenWidget.render initializes transform and composite context; AbstractWidget.managePaint invokes render before traversing children, with visibility checks. DecoratorWidget and HWGManager have stock filename-based bitmap loading calls, and DecoratorWidget has an explicit bitmap destruction path. This is a better candidate than repurposing a stock TV image. Candidate: scoped background at the beginning of the selected screen's rendering lifecycle, preserving existing widget children and native composite ownership. Native depth/compositing order, resource visibility, invalidation and lifecycle still require execution-level proof. Do not infer paint order alone establishes visual z-order. Do not change shared firmware or startup script yet.

Prior cloud routing review run 46478468070: 8/8 passed, metadata model only. This new real-ROM test ran locally, not on GitHub. No installer, restore package, or NAS v3.752 changes produced. Next gate is an actual renderer adapter with proven loading, layering and cleanup, plus a verified way to load the adapter on this legacy J9 runtime.
