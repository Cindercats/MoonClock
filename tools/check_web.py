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

# 1. every data.xxx the page reads is sent by the clock
sent = to_web | runtime | {"dates"}
for name in sorted(set(re.findall(r"\bdata\.(\w+)", js))):
    if name not in sent:
        errors.append("the page reads data.%s but the clock does not send it" % name)

# 2. every name the page saves is accepted by the clock
block = re.search(r"let data = \{(.*?)\n\s*\};", js, re.S)
body = re.sub(r"//[^\n]*", "", block.group(1))
accepted = from_web | {"dates"}
for name in re.findall(r"(\w+):\s", body):
    if name not in accepted:
        errors.append("the page sends %s but the clock ignores it" % name)

# 3. every setting the page may change has a control (times and location are shown differently)
special = {"dayStartMinutes", "nightStartMinutes", "onMinutes", "offMinutes", "latitude", "longitude"}
for name in sorted(from_web):
    if name in special or name == "wifiPassword":
        continue
    if 'id="%s"' % name not in html:
        errors.append("no control with id %s" % name)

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
