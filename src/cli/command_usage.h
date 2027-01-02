// MG-4144: the usage of each midigenesis command that reads its own options. `midigenesis COMMAND --help` prints it on
// standard output; a wrong call prints the same text where that command always printed it.
#pragma once

#include <ostream>

void writeAdherenceUsage(std::ostream& os);
void writeFactoryPostUsage(std::ostream& os);
void writeFactoryToolUsage(std::ostream& os);  // brief, pool, record, ...
void writeJudgeUsage(std::ostream& os);
void writeLanesUsage(std::ostream& os);
void writeLifecycleUsage(std::ostream& os);
void writeListenUsage(std::ostream& os);
void writeMemoryUsage(std::ostream& os);
void writeMglUsage(std::ostream& os);
void writeNollmUsage(std::ostream& os);
void writeRecipesUsage(std::ostream& os);
void writeRevisionsUsage(std::ostream& os);
void writeSeamPreviewUsage(std::ostream& os);
void writeTargetUsage(std::ostream& os);
void writeTensionRankUsage(std::ostream& os);

namespace mg::cli {
void writeEnvelopeUsage(std::ostream& os);
void writeReviewStdioUsage(std::ostream& os);
}  // namespace mg::cli
