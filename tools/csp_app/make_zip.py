#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Content Manager にドラッグ&ドロップでインストールできる zip を作る。

    python tools/csp_app/make_zip.py
    → tools/csp_app/dist/AnalogClusterLink.zip

zip の中身は Assetto Corsa のフォルダ構成 (apps/lua/AnalogClusterLink/...) になっている。
手動で入れる場合は AnalogClusterLink フォルダを <assettocorsa>/apps/lua/ にコピーしてもよい。
"""

import pathlib
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
APP = HERE / "AnalogClusterLink"
DIST = HERE / "dist"


def main():
    DIST.mkdir(exist_ok=True)
    out = DIST / "AnalogClusterLink.zip"
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(APP.rglob("*")):
            if f.is_file():
                z.write(f, pathlib.PurePosixPath("apps/lua/AnalogClusterLink") / f.relative_to(APP).as_posix())
    print(f"作成: {out}")


if __name__ == "__main__":
    main()
