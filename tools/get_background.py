"""Downloads the menu's backdrop photo into third_party/menu/dayto2pe/
(build.sh and tools/windows/build.py run it; nothing happens when a
background.png or .jpg is already there, yours or an earlier download).

The photo: "A racetrack curve and grandstands are shown" (Daytona
International Speedway) by Haomeng Yang on Unsplash,
https://unsplash.com/photos/a-racetrack-curve-and-grandstands-are-shown-gEEHEm6yxIY
under the Unsplash License (https://unsplash.com/license): free to use,
copy and change, commercial use included, no permission or credit needed
(credit given in docs/DAYTONA2.md); it may not be sold without significant
changes, nor gathered with other Unsplash photos into a similar service.

A download that fails only leaves the menu's drawn backdrop: the build goes on.
"""
import hashlib
import os
import sys
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DEST_DIR = os.path.join(ROOT, "third_party", "menu", "dayto2pe")
# The photo's file on Unsplash's image server (where its page's download
# button leads; the page itself turns Python away), then the page's link
URLS = ["https://images.unsplash.com/photo-1740784771841-6d2188d21f20?ixlib=rb-4.1.0&q=85&fm=jpg&crop=entropy&cs=srgb"
        "&dl=haomeng-yang-gEEHEm6yxIY-unsplash.jpg",
        "https://unsplash.com/photos/gEEHEm6yxIY/download?force=true"]
SHA256 = "2bdc521ce43356298da57bfedd144164250e4c940b39a1bca5b68d09c3ab0e85"   # 6000 x 4000, 3.0 MB


def main():
    dest_dir = sys.argv[1] if len(sys.argv) > 1 else DEST_DIR   # (another folder: a test)
    if any(os.path.exists(os.path.join(dest_dir, n)) for n in ("background.png", "background.jpg")):
        return 0
    os.makedirs(dest_dir, exist_ok=True)
    dest = os.path.join(dest_dir, "background.jpg")
    print("Downloading the menu's backdrop (a photo of Daytona International Speedway by Haomeng Yang, Unsplash; 3 MB)",
          flush=True)
    data, problem = None, ""
    for url in URLS:
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "Daytona2Native-build"})
            with urllib.request.urlopen(req, timeout=60) as r:
                got = r.read()
        except OSError as e:
            problem = str(e)
            continue
        if hashlib.sha256(got).hexdigest() == SHA256:
            data = got
            break
        problem = "not the expected file"
    if data is None:
        print(f"(The backdrop could not be downloaded: {problem}. The menu draws its own.)")
        return 0
    with open(dest + ".part", "wb") as f:
        f.write(data)
    os.replace(dest + ".part", dest)
    print(f"  {dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
