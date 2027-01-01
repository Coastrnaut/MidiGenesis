# Data model: listing of a folder

| Name | Fields | Rules |
|---|---|---|
| Listed entry | path; is a file; is a folder | both looked at behind a link; an entry that is neither is listed with both false |
| Listing | the entries, each folder before its content | whole, or a refusal; never a part |
| Refusal | exit 3, `evidence.io.list`, text with the path below the walked folder | nothing is written before it |

Nothing stored changes: `bundle.zip`, `bundle-manifest.json` and the lineage records keep their format.
