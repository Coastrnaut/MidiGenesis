# Data model: MG-1041
- **BundleOptions.replace**: bool, default false.
- **Errors**: `bundle.exists` (target exists, no replace), `bundle.unsafe_name` (`..` segment), `bundle.no_parent`,
  `bundle.io`, `bundle.swap` (restore message).
- **manifest.json `identity`**: byte_identical [patterns], build_dependent [file#field], audio (text).
- **Helper folders**: `<safe>.partial-<token>`, `<safe>.previous-<token>`; only the creating call removes them.
