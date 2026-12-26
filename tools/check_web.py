"""Checks that the web page and the settings table agree on every name.

Run:  python tools/check_web.py
(It replaces the old C++ test, and needs only Python.)
"""
import os
import re
import sys

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
table = open(os.path.join(root, "firmware", "lib", "MoonLogic", "Settings.cpp"), encoding="utf-8").read()
js = open(os.path.join(root, "web", "app.js"), encoding="utf-8").read()
html = open(os.path.join(root, "web", "index.html"), encoding="utf-8").read()

rows = re.findall(r'^\s*\{"(\w+)",\s*(?:"\w+"|nullptr),.*?,\s*(true|false),\s*(true|false)\},', table, re.M)
if len(rows) < 30:
    sys.exit("could not read the settings table (found %d rows)" % len(rows))
from_web = {n for n, f, t in rows if f == "true"}
to_web = {n for n, f, t in rows if t == "true"}
runtime = set(re.search(r'kRuntimeConfigFields\[\] = \{(.*?)nullptr', table, re.S).group(1).replace('"', "").replace(",", " ").split())
errors = []

listed = re.search(r"const SETTINGS = \[(.*?)\];", js, re.S)
saved = re.findall(r"'(\w+)'", listed.group(1)) if listed else []

# 1. every data.xxx the page reads, and every setting it shows, is sent by the clock
sent = to_web | runtime
for name in sorted(set(re.findall(r"\bdata\.(\w+)", js)) | set(saved)):
    if name not in sent:
        errors.append("the page reads %s but the clock does not send it" % name)

# 2. the page's list has every setting it may change, once. The Wi-Fi details are saved by their own button
wifi = {"wifiSsid", "wifiPassword"}
for name in sorted(set(saved) - from_web):
    errors.append("the page sends %s but the clock ignores it" % name)
for name in sorted(from_web - wifi - set(saved)):
    errors.append("%s is missing from SETTINGS in web/app.js" % name)
for name in sorted(n for n in set(saved) if saved.count(n) > 1):
    errors.append("%s is in SETTINGS in web/app.js twice" % name)

# 3. every setting the page may change has one control
for name in sorted(from_web):
    if html.count('id="%s"' % name) != 1:
        errors.append("web/index.html needs one control with id %s" % name)

# 4. the version shown on the page is the program's version
version = re.search(r'MOONCLOCK_VERSION "([^"]+)"', open(os.path.join(root, "firmware", "include", "Version.h"), encoding="utf-8").read()).group(1)
if "Version " + version not in html:
    errors.append("web/index.html does not say Version %s (see firmware/include/Version.h)" % version)

# 5. every test button names an effect
src = os.path.join(root, "firmware", "src")
effects = {n for f in os.listdir(src) if f.startswith("Effect")
           for n in re.findall(r'const Effect \w+ = \{ "(\w+)"', open(os.path.join(src, f), encoding="utf-8").read())}
tests = set(re.findall(r"testEffect\('(\w+)'", html))
if not tests or not effects:
    errors.append("could not read the test buttons or the effects")
for name in sorted(tests - effects):
    errors.append("the page tests %s but there is no effect with that name" % name)

if errors:
    print("\n".join(errors))
    sys.exit(1)
print("web page and settings table agree (%d names checked)" % len(from_web))
