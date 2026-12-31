# editor-api-errors Specification

## Purpose

Define how the editor API reports errors over HTTP.

## Requirements

### Requirement: Errors carry their HTTP status
Every editor API response that reports a failure SHALL use the matching HTTP status (`400`, `404`,
`409`, `500`, `503`, `504`) together with its JSON body.

#### Scenario: Invalid runtime loop
- **WHEN** a runtime loop ends before it starts
- **THEN** the response status is `400 Bad Request`
