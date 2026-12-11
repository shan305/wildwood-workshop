#!/usr/bin/env bash
# Source from the repository root. An externally installed toolchain works too.
workshop_tools="${WORKSHOP_TOOLS:-$PWD/../../work/toolchain}"
if [ -d "$workshop_tools/cmake-wheel/cmake/data/bin" ]; then
  export PATH="$workshop_tools/cmake-wheel/cmake/data/bin:$PATH"
fi
if [ -f "$workshop_tools/emsdk/emsdk_env.sh" ]; then
  source "$workshop_tools/emsdk/emsdk_env.sh"
fi
unset workshop_tools
