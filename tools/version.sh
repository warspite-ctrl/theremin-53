#!/bin/sh
# prints the version number from src/DistrhoPluginInfo.h
sed -nE 's/^#define T53_VERSION_(MAJOR|MINOR|PATCH) ([0-9]+).*/\2/p' "$(dirname "$0")/../src/DistrhoPluginInfo.h" | paste -sd. -
