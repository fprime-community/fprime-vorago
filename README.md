# fprime-vorago

This repository contains common components and support software for the Vorago [VA41620][1]/[VA41630][2] microcontrollers running with no RTOS (i.e. on the bare metal). We anticipate the possibility of expanding this repository to support RTOSes and other Vorago microcontrollers.

This repository is maintained by a development group within JPL. Contact [Cel Skeggs][3] for more information.

 [1]: https://www.voragotech.com/products/microcontrollers/arm-cortex-m4-family/va41620
 [2]: https://www.voragotech.com/products/microcontrollers/arm-cortex-m4-family/va41630
 [3]: mailto:cel.a.skeggs@jpl.nasa.gov

Documentation may be available from the vendor. Check with your organization to see if you already have a copy of the documentation.

## Reference Deployment

See [fprime-vorago-reference][5] for an example of a simple application using this support package.

 [5]: https://github.com/fprime-community/fprime-vorago-reference/

## Build Artifact Installation

`register_with_bsp` installs its artifacts (ELF, map, objdump, bin, hex, and any combined bootloader images) using F Prime's install wrapper (`cmake/target/fprime_install.cmake`), the same mechanism F Prime uses for its own artifacts and follows any `DESTDIR` specifications.

## Development Container

This project relies on [a Clang/LLVM ARM Toolchain specialized for the VA41630][4];

 [4]: https://github.com/fprime-community/llvm-vorago-arm-toolchain

We suggest building a development container for your project based on the
following pre-built image:

    FROM ghcr.io/fprime-community/llvm-vorago-arm-toolchain:lvat-23.1.0.1

(If you do not need any additional software beyond what is already contained in
this image, you can use it directly.)
