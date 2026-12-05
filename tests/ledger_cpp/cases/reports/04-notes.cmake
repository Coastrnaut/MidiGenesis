# Notes: pipes, Unicode whitespace, a long note (truncation at 220 code points), decision notes matched only through
# letter case and Python's extra case equivalences (long s, Kelvin sign, dotted I), R6 proposal notes, a divergence.
string(JSON doc SET "${doc}" features 707 notes [=[["autonomous choice | with pipe", "a b c\u0085d　e", "AUTONOMOUS LEAD", "bloc\u212aed on X", "lead sess\u0131on Y", "lead sess\u0130on Z", "lead seſſion picked", "R6 id: R6-999 owner", "R6 proposal owner thing", "R6 amendment owner", "OWNER said yes", "İnfo only"]]=])
string(JSON doc SET "${doc}" features 708 notes [=[["xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx                yyyyyyyyyyyyyyyyyyyyyyyy owner"]]=])
string(JSON doc SET "${doc}" features 709 divergence [=["independent | of MG-001 by the lead"]=])
string(JSON doc SET "${doc}" features 99 notes [=[["owner note before Round 2 is not listed"]]=])
