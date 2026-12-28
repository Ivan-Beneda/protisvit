"""Collect the runtime's legal notices before packaging the Windows build.

The project fonts and surface records already live in Notices/. This helper
reads license files from a local UE 5.9 installation. Missing supplemental
texts can only be downloaded with the explicit --fetch option.
"""
from pathlib import Path
from urllib.request import Request, urlopen
import argparse
import hashlib

ENGINE = """Blake3_License.txt
Expat_License.txt
Freetype2.14.1_License.TXT
Harfbuzz_v12.2.0.license
HarfBuzz_UCDN_License.txt
ICU_v78.1.license
Imath_LICENSE.txt
JPEG_License.txt
libjpeg-turbo_License.txt
libPNG_v1.6.44_License.txt
LibTiff_License.txt
libwebsockets_notice.txt
MikkTSpace_License.txt
MsQuic_License.txt
nghttp2_v1.64.0.license
Noto_License.txt
NVAPI_v615.license
NVIDIA Aftermath SDK_v2025.5.0.251114 (a5c10ac5-23d6-4a87-9630-a522f9e02023).license
OggVorbis1.2.0_License.txt
oneTBB_LICENSE.txt
OpenAPV_vv0.2.0.1.license
OpenSSL_License.txt
ROBOTO_License.txt
VorbisQualityImprovements_License.txt
xxHash_License.txt
rapidjson_License.txt
AndroidOpenSourceProject_License.txt""".splitlines()

SUPPLEMENT = {
    "AMD-AGS.txt": ("GPUOpen-LibrariesAndSDKs/AGS_SDK/master/ags_lib/LICENSE.txt",
        "23a6e8fc35de67d8c703134a6539736317438a5d9f90ab9ca9d04236ebf6ac81"),
    "Draco.txt": ("google/draco/main/LICENSE",
        "d3709b0fb4b8a94bbb1d02b8a2e484f258b0d9c5c5a01f940391f3fe662cd1a4"),
    "OpenJPH-0.24.0.txt": ("aous72/OpenJPH/0.24.0/LICENSE",
        "5ddf5177863dfc9ab65fa129d587db651241f00e21ed2427b218bea997591f98"),
    "OpenColorIO-2.5.1.txt": ("AcademySoftwareFoundation/OpenColorIO/v2.5.1/LICENSE",
        "82a40c52065ee968aa62015735e84378ac11425db7a233e6a2dcd2c83fc24276"),
    "OpenEXR-3.4.3.txt": ("AcademySoftwareFoundation/openexr/v3.4.3/LICENSE.md",
        "84853c91d4c2e0310741d4773469d98bb93e61029608e0ba0882a3fffdf330bd"),
    "SpeexDSP.txt": ("xiph/speexdsp/master/COPYING",
        "2654a4264b2bfe298dedc508748d140111840c315cc8eb646a3a68c13fa75b01"),
    "zlib-1.3.txt": ("madler/zlib/v1.3/LICENSE",
        "845efc77857d485d91fb3e0b884aaa929368c717ae8186b66fe1ed2495753243"),
    "yaml-cpp.txt": ("jbeder/yaml-cpp/0.8.0/LICENSE",
        "aa6fcc27be034e41e21dd832f9175bfe694a48491d9e14ff0fa278e19ad14f1b"),
    "pystring.txt": ("imageworks/pystring/master/LICENSE",
        "f7f060301402ea0b5c507b865b1a9de037d4d7b24f37422a93b70fe9c7a9b78a"),
    "minizip-ng.txt": ("zlib-ng/minizip-ng/4.0.10/LICENSE",
        "675181c03fc1302a1c8554c00f7be9bb420c5dbc9dcc2013433cec144413de03"),
    "curl-8.17.0.txt": ("curl/curl/curl-8_17_0/COPYING",
        "e18f1989333b70044b2adfb7dc2f905d0119dbdcac3bc9f4bc9d540e3a29de5b"),
    "ITT.txt": ("intel/ittapi/master/LICENSES/BSD-3-Clause.txt",
        "cf48cdd9ed87c2031b68fb1b9f4cfb55d00dcf815b21a30bf8304aa1e5e6f76a"),
    "MIT.txt": ("spdx/license-list-data/main/text/MIT.txt",
        "b05785f9f18e6716bab63424b11454513b9943a222595b70411009202fc592b5"),
    "Ogg-1.2.2.txt": ("xiph/ogg/v1.2.2/COPYING",
        "d2ab5758336489da61c12cc5bb757da5339c4ae9001f9bb0562b4370249af814"),
    "Vorbis-1.3.2.txt": ("xiph/vorbis/v1.3.2/COPYING",
        "414bfd5d8ee64395a9231d6386188461500052c10915bee08b18bfa9489dd0b3"),
    "Opus-1.3.1.txt": ("xiph/opus/v1.3.1/COPYING",
        "8338ce8d922bb4416ce3dd1e5680173332435e3f0755007ac7801ccd674fe682"),
}


def store(path, data):
    if not path.exists():
        with path.open("xb") as file:
            file.write(data)
    if path.read_bytes() != data:
        raise IOError(f"Review existing notice {path.name}")


def collect(engine, cache, out, fetch):
    third = engine / "Source/ThirdParty"
    out.mkdir(parents=True, exist_ok=False)
    cache.mkdir(parents=True, exist_ok=True)
    sources = []
    for name in ENGINE:
        blob = (third / "Licenses" / name).read_bytes()
        dest = "Aftermath.txt" if name.startswith("NVIDIA Aftermath") else name
        store(out / dest, blob)
        sources.append(f"{dest}   Engine/Source/ThirdParty/Licenses/{name}")
    root = "https://raw.githubusercontent.com/"
    for name,(ref,sha) in SUPPLEMENT.items():
        path = cache / name
        url = root + ref
        if not path.exists() and fetch:
            request = Request(url, headers={"User-Agent": "Protisvit-release-notices/1.0"})
            with urlopen(request, timeout=30) as reply:
                raw = reply.read(120000)
            if hashlib.sha256(raw).hexdigest() != sha:
                raise ValueError(f"Upstream license changed. Review {url}.")
            store(path, raw)
        raw = path.read_bytes()
        if hashlib.sha256(raw).hexdigest() != sha:
            raise ValueError(f"Incorrect license checksum for {name}")
        if name == "MIT.txt":
            raw = raw.replace(b"<year> <copyright holders>", b"2025 Intel Corporation")
            name = "IntelExtensionsFramework.txt"
        store(out / name, raw)
        sources.append(f"{name}   {url}")
    pas = next((third / "libpas").rglob("bmalloc_heap_ue.h"))
    header = pas.read_text(encoding="utf-8-sig").split("*/",1)[0].strip()
    if not header.startswith("/*") or "Redistribution" not in header or "#include" in header:
        raise ValueError("Check libpas copyright notice")
    store(out / "libpas.txt", (header+"\n */\n").encode())
    sources.append("libpas.txt   Engine/Source/ThirdParty/libpas, bmalloc_heap_ue.h license")
    store(out / "Sources.txt", ("\n".join(sources)+"\n").encode())
    print(f"Collected {len(sources)} runtime notices")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine",type=Path)
    parser.add_argument("cache",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--fetch",action="store_true")
    args=parser.parse_args()
    collect(args.engine,args.cache,args.output,args.fetch)
