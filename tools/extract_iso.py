#!/usr/bin/env python3
"""Extract SLES_518.15, SYSTEM.CNF, and IOPSOUND.IRX from the PAL FFX-2 disc image into baserom/."""
import hashlib, sys, pycdlib

iso_path = sys.argv[1]
want_sha1 = "8dffc8a3dd5eccb67d516574eb3f6717c26419e7"
iso = pycdlib.PyCdlib()
iso.open(iso_path)
for name in ("SLES_518.15", "SYSTEM.CNF", "IOPSOUND.IRX"):
    iso.get_file_from_iso(f"baserom/{name}", iso_path=f"/{name};1")
iso.close()
sha = hashlib.sha1(open("baserom/SLES_518.15", "rb").read()).hexdigest()
print("SLES_518.15 sha1", sha, "OK" if sha == want_sha1 else "MISMATCH")
