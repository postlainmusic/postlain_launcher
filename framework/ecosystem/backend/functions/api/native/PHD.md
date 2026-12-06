# Native auth route adapters

- `challenge.js` POST
- `login.js` POST
- `profile.js` GET
- `logout.js` POST
- `lease.js` GET
- `phone/` user-consented challenge and completion POST routes.
- `transfer/start.js` POST, authenticated old device creates a 10-minute one-time transfer token bound to platform and target device hash.
- `transfer/complete.js` POST, target device consumes the token once; old platform sessions are revoked and the single registered device is replaced.
