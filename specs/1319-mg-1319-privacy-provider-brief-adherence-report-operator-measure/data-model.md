# Data model: MG-1319
price: {input_tokens:int, output_tokens:int, cost_usd:number, estimate_label:string, session:string|null,
        limits:{max_requests, max_input_tokens, max_output_tokens, max_cost_usd}|null,
        used:{requests, input_tokens, output_tokens, cost_usd}|null,
        admission:"would_admit"|"would_refuse"|"no_session", dimension:string|null, budget:"session"|"role"|null,
        reason:string|null}
first_reservation (real run only, when charged and reserved): {attempt, input_tokens, output_tokens, cost_usd, estimate_label}
