#!/usr/bin/env python3
"""Check that the OpenXR clock API can be included after X11's CurrentTime macro."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
fixture = '''
#include <openxr/openxr.h>
#define CurrentTime 0L
#include "OpenOVR/Misc/xr_ext.h"
#include <type_traits>
static_assert(CurrentTime == 0L);
static_assert(std::is_same_v<decltype(&XrExt::GetCurrentXrTime), XrTime (XrExt::*)() const>);
'''
with tempfile.TemporaryDirectory(prefix='opencomposite-x11-clock-') as directory:
    source = Path(directory) / 'x11_clock.cpp'
    source.write_text(fixture)
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-Wall', '-Wextra',
                    '-Werror', '-fsyntax-only', '-I' + str(root),
                    '-I' + str(root / 'OpenOVR'),
                    '-I' + str(root / 'libs/openxr-sdk/include'), str(source)], check=True)
print('X11 CurrentTime macro and OpenXR clock declaration coexist')
