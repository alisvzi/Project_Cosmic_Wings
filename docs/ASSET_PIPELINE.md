# Asset Pipeline

## Intended workflow
1. Create original models and animation in Blender.
2. Export models as glTF 2.0.
3. Validate scale, orientation, naming, materials and animation clips.
4. Import through a deterministic asset pipeline.
5. Generate optimized runtime textures and meshes where appropriate.
6. Keep source assets separate from generated build artifacts.

## Art direction
Stylized 2.5D sci-fi arcade. Preserve gameplay readability and strong silhouettes. Use original ships, enemies, environments, effects, audio and UI assets.

## Initial asset categories
- Player ships and modular weapon attachments.
- Enemy archetypes and boss models.
- Projectiles and pickups.
- Space backgrounds, nebula layers and planets.
- Materials, shaders and particle textures.
- UI icons, fonts and audio.

Do not use unlicensed assets in a distributable build.
