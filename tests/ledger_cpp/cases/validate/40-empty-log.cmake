# A check without a recorded log is still a defective record (owner 2026-12-05: only an absent local file is info).
string(JSON doc SET "${doc}" features 1 checks 0 log [[""]])
set(EXPECT "MG-002: missing evidence log ")
