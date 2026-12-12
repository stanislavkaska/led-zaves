Import("env")
import os

# PNGdec >= 1.1.x includes "dsps_fft2r_platform.h" (and xtensa core headers)
# from s3_simd_rgb565.S, which PlatformIO does not pass to ASPPFLAGS by default.
libs_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32-esp32s3-libs")
if libs_dir:
    for rel in (
        ("include", "espressif__esp-dsp", "modules", "fft", "include"),
        ("include", "xtensa", "esp32s3", "include"),
        ("include", "xtensa", "include"),
    ):
        inc = os.path.join(libs_dir, *rel)
        if os.path.isdir(inc):
            env.Append(ASPPFLAGS=[f"-I{inc}"])
