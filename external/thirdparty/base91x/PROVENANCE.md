# Provenance

`base91x/` is vendored from [`r-lyeh/base91x`](https://github.com/r-lyeh/base91x) at
`ea37e05a3131a291f48ecbcb334f66bf48d9e374` (2015-05-10, "zlib/libpng license"), through SIREHNA's
mirror, and has been in xdyn since 2016. zlib/libpng license, © 2015 r-lyeh, in `LICENSE` from the
same commit. xdyn includes `base91.hpp` alone, from `xdyn/observers/DictObserver.cpp`.

## Local edits

Present since the import in 2016, and unchanged since:

- `base91.hpp`: `base<N>::encode(size_t, const void*)`, which encodes a buffer without copying it
  into a `std::string`; the `std::string` overloads call it.
- `base91.hpp`: Henke's original basE91 alphabet is the default, and r-lyeh's modified one is behind
  `USE_RLYEH_MODIFIED_DICT`, which nothing defines.
- `conversion.py`, which prints the character map from r-lyeh's alphabet to Henke's, is added.

`.travis.yml`, `README.md`, `base91.cpp`, `sample.cc` and `tests.cxx` are upstream's, unchanged. An
update is a copy from a newer commit, plus the edits listed here.
