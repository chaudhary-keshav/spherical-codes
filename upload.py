"""Upload the answers in codes/ that are better than the table right now. You start this yourself, once.

    python3 upload.py --credit "Your Name, 2026" --dry-run     show what would be sent, send nothing
    python3 upload.py --credit "Your Name, 2026"               ask for your email address, then send

The credit is the line that the table shows next to your answers. If a program or an AI model found them, say so there.

https://spherical-codes.org asks for the address so that its owner can contact you, and says it is not shown publicly.
The address is not saved. The link to the result is private; it is written to data/upload.txt, which git ignores.
"""
import argparse
import html
import http.cookiejar
import io
import re
import urllib.request
import uuid
import zipfile

import check
import run


def better_now():
    best = run.the_list()
    for f in sorted(run.BEST.glob("*.txt")):
        d, n = map(int, f.stem.split("_"))
        code = check.points(f, d)
        if len(code) == n and check.largest_cosine(code)[0] < run.listed(best, d, n):
            yield f


def send(site, fields, archive):
    """Fill in the form of the site like a browser does, and return the address and the text of the answer."""
    web = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
    page = f"{site}/upload-code"
    form = web.open(page, timeout=60).read().decode()
    fields = {"csrfmiddlewaretoken": re.search(r'name="csrfmiddlewaretoken" value="([^"]+)"', form)[1], **fields}
    edge = uuid.uuid4().hex
    parts = [f'--{edge}\r\nContent-Disposition: form-data; name="{k}"\r\n\r\n{v}\r\n'.encode() for k, v in fields.items()]
    parts.append(f'--{edge}\r\nContent-Disposition: form-data; name="file"; filename="codes.zip"\r\n'
                 "Content-Type: application/zip\r\n\r\n".encode() + archive + b"\r\n")
    request = urllib.request.Request(page, b"".join(parts) + f"--{edge}--\r\n".encode(), {
        "Content-Type": f"multipart/form-data; boundary={edge}", "Referer": page})
    with web.open(request, timeout=300) as answer:
        text = re.sub(r"<(script|style).*?</\1>|<[^>]+>", " ", answer.read().decode(), flags=re.S)
        return answer.url, " ".join(html.unescape(text).split())


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--credit", required=True, help="the line that the table shows next to your answers")
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--site", default=run.SITE, help=argparse.SUPPRESS)
    a = p.parse_args()
    files = list(better_now())
    print(f"{len(files)} answers are better than the table right now:", " ".join(f.stem for f in files))
    print(f"Credit: {a.credit}")
    if a.dry_run or not files:
        return
    email = input("Your email address (empty = stop): ").strip()
    if "@" not in email:
        return print("Stopped, nothing was sent.")
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, "w", zipfile.ZIP_DEFLATED) as z:
        for f in files:
            z.write(f, f.name)
    url, text = send(a.site, {"reference": a.credit, "email": email}, packed.getvalue())
    (run.DATA / "upload.txt").write_text(url + "\n")
    print(f"\nSent. Private link with the result: {url}\n\n{text[:3000]}")


if __name__ == "__main__":
    main()
