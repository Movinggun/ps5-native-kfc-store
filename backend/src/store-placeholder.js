"use strict";

// Local, opaque RGB PNG for packages whose metadata contains no artwork.
// Keep this public: Store image requests do not carry console credentials.
const PLACEHOLDER_PATH = "/api/art/kfc-placeholder-v1.png";
const PLACEHOLDER_PNG = Buffer.from(
  "iVBORw0KGgoAAAANSUhEUgAAAEAAAABACAIAAAAlC+aJAAAACXBIWXMAAAPoAAAD6AG1e1JrAAAAoElEQVRoge2SQQkAQRDDaqjvExH/flbEPcJAIQLS0PTjNNENugHoFbsLcZfoBt0A9IrdhbhLdINuAHrF7kLcJbpBNwC9Ynch7hLdoBuAXrG7EHeJbtANQK/YXYi7RDfoBqBX7C7EXaIbdAPQK3YX4i7RDboB6BW7C3GX6AbdAPSK3YW4S3SDbgB6xe5C3CW6QTcAvWJ3Ie4S3aAbgF7xDw/HBfCXguDQcAAAAABJRU5ErkJggg==",
  "base64");

module.exports = { PLACEHOLDER_PATH, PLACEHOLDER_PNG };
