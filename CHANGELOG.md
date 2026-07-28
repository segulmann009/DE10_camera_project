# Changelog

## v2.0 - Milestone 2

Changes and fixes since the last tag.

### Added

- Added single image mode and quad image mode.
  - Lead: [Phillip Mann-Segal]

- Added support for displaying four image outputs: original, flipped, blurred, and edge-detected.
  - Lead: [Phillip Mann-Segal]

- Added image flipping across both axes.
  - Lead: [Jason]

- Added box blur using a 3×3 convolution kernel.
  - Lead: [Jason]

- Added Sobel edge detection using X and Y convolution kernels.
  - Lead: [Phillip]

- Added DE10 board input controls for switching display modes and selecting image outputs.
  - Lead: [Jason]

- Added accelerometer-based controls for image selection and quad image rotation.
  - Lead: [Phillip]

- Added multi-processor support to separate communication, image processing, and display tasks.
  - Lead: [Luke]

- Added shared-memory communication and synchronisation between processors.
  - Lead: [Luke]

- Added benchmarking for frame processing and display performance.
  - Lead: [Luke]

- Added colour images.
  - Lead: [Luke]
 
- Optimise Edge Detection.
  - Lead: [Luke]

### Changed

- Updated the camera/display pipeline to support both full-size and downscaled image outputs.
  - Lead: [Jason/Luke]

- Updated the image buffer structure to store multiple processed image outputs.
  - Lead: [Luke]

- Updated display logic to support both single and quad image modes.
  - Lead: [Phillip]

- Updated processing logic so only required image outputs are generated for the current display mode.
  - Lead: [Phillip]
