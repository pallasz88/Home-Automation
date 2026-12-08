# ADR 0004: Atomic file persistence for heating state

- Status: Accepted
- Date: 2026-12-08

## Context

A restart during lockout must not re-enable heating early. State persistence
must remain an infrastructure concern and tolerate interrupted writes.

## Decision

Define an `IStateStore` port and a JSON file implementation in infrastructure.
Write to a sibling temporary file and atomically rename it into place. Persist
the heating state, pause flag, and lockout end. Missing or corrupt state starts
Idle and emits a warning; loading state never issues a relay command.

## Consequences

The state path is mounted on a writable named volume. The domain stays
filesystem- and JSON-independent, and backend startup alone cannot change the
relay state.
