#!/bin/sh
set -eu
root=$1
test "$(git -C "$root" hash-object presets/sweetspot.conf)" = 5637f20e9e92ccbc3001823c6a97a6ef929007b9
test "$(git -C "$root" hash-object shaders/zfast_crt_geo.glsl)" = a7b1348da22a2afffb5466bd56072bf2142d9130
test "$(git -C "$root" hash-object shaders/zfast_crt_geo_tuned.glsl)" = 09da558a317a2df40e751fb61eb97e1d55b3bb60
