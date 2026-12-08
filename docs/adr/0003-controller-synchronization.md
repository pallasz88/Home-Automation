# ADR 0003: Serialize heating controller operations

- Status: Accepted
- Date: 2026-12-08

## Context

Poller ticks and REST commands can access a device's heating policy and relay
concurrently. Interleaved decisions or relay writes could violate the policy.

## Decision

Use one mutex per `HeatingController`. A controller operation acquires that
mutex while it reads/updates policy state and executes the resulting switch
command, so operations are serialized per device. Keep the device registry
immutable after composition. The poller owns a `std::jthread` per enabled
device and joins workers on graceful shutdown.

## Consequences

Operations for one device are ordered and state transitions are atomic from
the controller's perspective. A bounded HTTP request timeout bounds the time
another request may wait behind a device operation. Different devices remain
independent.
