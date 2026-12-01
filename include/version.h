/* Game versions in release order. The build passes -DVERSION=VERSION_<X> and force-includes this header
   (Makefile, tools/version.py), so every file sees the names; the default build is VERSION_JP, the original.
   Differences are written as deltas on the JP code: `#if VERSION >= VERSION_US` for what the localized
   builds added or changed, `#if VERSION == VERSION_EU` for what only EU has. */
#ifndef VERSION_H
#define VERSION_H

#define VERSION_JP 0 /* ULJM-05151, Yu-Gi-Oh! Duel Monsters GX Tag Force */
#define VERSION_US 1 /* ULUS-10136 */
#define VERSION_EU 2 /* ULES-00600, En/Fr/De/Es/It */

#ifndef VERSION
#error "VERSION is not defined: build with -DVERSION=VERSION_JP (or _US, _EU)"
#endif

#endif
