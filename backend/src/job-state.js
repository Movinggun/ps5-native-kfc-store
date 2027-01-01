"use strict";

// A job only blocks catalogue publication while it is genuinely progressing.
// Abandoned transfers keep their last phase ("downloading") after the client
// disappears, and a stuck record would otherwise defer publication forever.
function isActiveTransfer(job) {
  if (!job || typeof job !== "object") return false;
  if (job.phase !== "queued" && job.phase !== "downloading") return false;
  if (job.stalled || job.error) return false;
  return true;
}

module.exports = { isActiveTransfer };
