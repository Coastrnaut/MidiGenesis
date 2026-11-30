# Contract: evaluation view (core) and panel (studio)

Core (`midigenesis/analysis/evaluation_view.h`, Qt-free):

```cpp
std::vector<std::string> defaultBreakdownMetrics();
Result<EvaluationView> buildEvaluationView(const Composition& c, const std::vector<std::string>& ids = defaultBreakdownMetrics());
std::vector<CandidateDifference> candidateDifferences(const std::vector<MetricValue>& a, const std::vector<MetricValue>& b);
std::string evaluationViewJson(const EvaluationView& v);     // schema mg.evaluation_view.v1
std::string evaluationViewCsv(const EvaluationView& v);      // kind,row,column,value
std::string differencesJson(const std::vector<CandidateDifference>& d, const std::string& a, const std::string& b);
std::string differencesCsv(const std::vector<CandidateDifference>& d);      // metric,a,b,delta
std::string differencesLongCsv(const std::vector<CandidateDifference>& d);  // difference,<metric>,a|b|delta,<value>
```

Studio (`src/gui/evaluation.h`): `EvaluationPanel(StudioDocument*)` with `refresh()`, `setCandidates(a, b, nameA,
nameB)`, `exportJson(path, &err)` (view JSON + `candidates`), `exportCsv(path, &err)` (view CSV + difference
rows), model accessors, `plot()`; object names `evaluationPanel`, `evaluationPlot`, `evaluationRefresh`,
`evaluationExportJson`, `evaluationExportCsv`; dock `dockEvaluation` in `MainWindow`, accessor `evaluation()`.
