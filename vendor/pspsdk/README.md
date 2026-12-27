PSPSDK source provenance and usage

This project uses upstream PSPSDK for platform headers and libraries. Pin: see PSPSDK-REVISION. The application build consumes an installed SDK prefix through PSPSDK_ROOT (or PSPDEV/psp). Run make psp-sdk-check and make psp-sdk-flags. The SDK cross GCC/binutils are not permitted to compile or link application code; TCC must do that. Preserve upstream license notices for imported source.
