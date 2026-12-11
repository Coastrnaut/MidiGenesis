# Contract: the shard argument of the two client checks

`cmake -DPYTHON=… -DREPO=… -DWORK=… -DWS=… [-DSHARD=K/N] -P tests/r6/operator/client/client_parity.cmake`
(and `tests/r6/operator/driver/authored_replay.cmake`).

- SHARD absent or empty: 1/1, every case (unchanged behaviour).
- SHARD = K/N (1 ≤ K ≤ N): only cases/units with index mod N = K − 1 run. Case folders, problem lines and the OK line
  (`r6_studio_client_cli_parity: OK (…)`, `r6_operator_authored_replay: OK (…)`) are unchanged. The summary JSON gains
  `"shard": "K/N"`.
- CTest names: `cli.r6_studio_client_cli_parity`, `cli.studio_client_cli_parity.shard2`, `.shard3`, `.shard4`;
  `cli.r6_operator_authored_replay`, `cli.operator_authored_replay.shard2`, `.shard3`, `.shard4` (shards 2..4 registered
  from tests/operator_shards.cmake).
