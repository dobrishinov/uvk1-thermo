# The F4HWN app SDK

These four files come unchanged from the F4HWN firmware,
github.com/armel/uv-k1-k5v3-firmware-custom, `App/apps/`, at commit
`11035b83` (F4HWN v7.0.0, App API level 4), Apache License 2.0:

| File | What it is |
|---|---|
| `app_api.h` | the services the firmware gives an app, and the key codes |
| `app_overlay.h` | the `.app` header and the overlay layout |
| `pack_app.py` | turns the linked binary into an `.app` file |
| `app_assets.py` | builds the asset tables (texts, bitmaps) read with `asset_read` |

They are kept here so that the app always builds the same way. To move to a
newer firmware's SDK, copy the four files from its `App/apps/`, build, and test
on the radio.
