# Test patterns: prefixes, escaped dots, commas and spaces, the package token, an empty pattern; checks without any
# test pattern ("full CTest suite").
string(JSON doc SET "${doc}" features 710 checks [=[[{"tests": "governance\\.|cli\\.foo, ledger_cpp ,package,unit_does_not_exist"}, {"exit_code": 0}, {"tests": ""}]]=])
string(JSON doc SET "${doc}" features 711 checks [=[[{"kind": "native-windows"}]]=])
string(JSON doc SET "${doc}" features 712 checks "[]")
