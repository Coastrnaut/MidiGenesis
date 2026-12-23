# Contract: MG-2601 taste loop (namespace mg::pref)

```text
Result<std::vector<OrderPosition>> parseOrderPositions(const Json& order);          // pref.bind.order
Result<std::vector<TakeBinding>>   takeBindingsFromJson(const Json& bindings);      // pref.bind.take
Result<BoundRanking> bindRanking(const LoopPackage&, const LoopResult&, const std::vector<OrderPosition>&,
                                 const std::vector<TakeBinding>&);                   // pref.bind.take | pref.bind.position
Json boundRankingJson(const BoundRanking&);   // schema mg.listening.bound_rank/1
Result<TasteModel> learnTaste(const LoopResult&, const std::vector<FeatureRow>&);    // pref.taste.features | pref.taste.insufficient
Result<TastePredictions> predictTaste(const TasteModel&, const std::vector<FeatureRow>&);  // pref.taste.features
Json tastePredictionsJson(const TastePredictions&);   // schema mg.taste.predictions/1
std::string tastePredictionsText(const TastePredictions&);
```

JSON `mg.listening.bound_rank/1`: {schema, package, provenance, owner_listening, synthetic, entries [{position (rank),
id, order_position, run, cell, compared, strength, standard_error, low, high, weight, preferred_over_average}],
unbound_positions [int]}.

JSON `mg.taste.predictions/1`: {schema, provenance, owner_listening: false, label "predicted from <provenance>
ratings, not listening", model {features, weights, intercept, residual_spread, takes_used}, predictions [{rank, id,
strength, low, high, preferred_over_average}]}.
