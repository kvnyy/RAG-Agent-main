class DomainError(Exception):
    code = "domain_error"
    status_code = 400


class NotFoundError(DomainError):
    code = "not_found"
    status_code = 404


class PermissionDeniedError(DomainError):
    code = "permission_denied"
    status_code = 403


class ConflictError(DomainError):
    code = "conflict"
    status_code = 409


class ValidationError(DomainError):
    code = "validation_error"
    status_code = 422


class DependencyUnavailableError(DomainError):
    code = "dependency_unavailable"
    status_code = 503


class UnsupportedTextError(ValidationError):
    code = "unsupported_text"


class FencingError(ConflictError):
    code = "stale_fencing_token"


class PermanentJobError(DomainError):
    code = "permanent_job_error"
