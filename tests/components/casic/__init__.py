from tests.testing_helpers import ComponentManifestOverride


def override_manifest(manifest: ComponentManifestOverride) -> None:
    # casic declares uart on its geolocation platform, which the harness does not walk
    manifest.dependencies = manifest.dependencies + ["uart", "geolocation", "nmea"]
