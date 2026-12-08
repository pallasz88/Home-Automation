# ADR 0002: Named time zones and daylight-saving transitions

- Status: Accepted
- Date: 2026-12-08

## Context

Heating target times must remain local wall-clock times across daylight-saving
transitions, and the configured zone may differ from the host's default zone.
Changing the process-wide `TZ` environment variable is mutable global state
and is unsuitable for concurrent API and poller threads.

## Decision

Use the `date` library's named-zone database interface with the configured
IANA zone (default `Europe/Budapest`). Keep the system `tzdata` package in the
runtime image. Inject `IClock` into application/domain-facing services and
test schedule calculations with fixed instants spanning both DST transitions.

## Consequences

No process-wide timezone mutation is required. Runtime images must include
current timezone data, and timezone-data updates are part of regular image
maintenance.
