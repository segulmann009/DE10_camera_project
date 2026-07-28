To set up and execute this project, clone the git repository, open M2.qpf in quartus and compile the project with M2.v as the top level instatiation module. Then program a DE10-Lite with the compiled hardware code. Then in eclipse open the M1 folder, regenerate the BSP if required, build the M1 project, and click run.  

Changes Since Milestone 1

Since Milestone 1, the system has been extended from a basic camera-to-VGA display into a multi-mode image processing system.

Key functionality added:

- Added **single image mode** and **quad image mode**.
- Added support for displaying four image outputs:
  - Original image
  - Flipped image
  - Blurred image
  - Edge-detected image
- Implemented **image flipping** across both axes.
- Implemented **box blur** using a 3×3 convolution kernel.
- Implemented **Sobel edge detection** using X and Y convolution kernels.
- Added user controls for switching display modes and selecting image outputs.
- Added accelerometer-based controls for image selection/rotation.
- Added multi-processor support to separate communication, image processing, and display tasks.
- Added shared-memory communication and synchronisation between processors.
- Added benchmarking to compare frame processing performance across display modes.

Milan Danuka Haputhanthri, MilanHapu, 34916377, mhap0003@student.monash.edu  

Luke Hanna, lha-n, 34976973, lhan0050@student.monash.edu  

Phillip Mann-Segal, segulmann009, 33110603, pman0031@student.monash.edu  

Jason Antman, jasonantman19, 33096562, jant0013@student.monash.edu  

