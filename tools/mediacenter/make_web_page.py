#!/usr/bin/env python3
# Makes web_page.h (the page of "Video da internet" for the phone, in the
# player) from web_page.html. Run it after each change of web_page.html:
#   make_web_page.py > web_page.h
import os

here = os.path.dirname(os.path.abspath(__file__))
page = open(os.path.join(here, "web_page.html"), "rb").read().replace(b"\r\n", b"\n")
print("// Made by make_web_page.py from web_page.html. Do not edit.")
print("static const char web_page[] =")
for line in page.splitlines(True):
    out = ""
    for b in line:
        c = chr(b)
        if c == "\n": out += "\\n"
        elif c in '"\\': out += "\\" + c
        elif c == "?": out += "\\?"  # no trigraphs
        elif 0x20 <= b < 0x7F: out += c
        else: out += "\\%03o" % b
    print('\t"%s"' % out)
print("\t;")
