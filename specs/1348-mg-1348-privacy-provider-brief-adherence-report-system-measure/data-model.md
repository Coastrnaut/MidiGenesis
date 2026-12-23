# Data model: MG-1348
price.worst_case: {calls:int (= max_turns + 1), input_tokens:int, output_tokens:int, cost_usd:number,
                   upper_bound:string (fixed sentence, always present), covered:bool|null, dimension:string|null}
