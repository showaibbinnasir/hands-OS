## 1.5.1
- The Store page follows the store by itself. An app that was taken out, or came in, no longer needs a restart of handsDeveloper to show.

## 1.5.0
- Requests, for the owner of the store: everyone's apps arrive on a new page. Play the app, read its code, see its checks, then accept or decline it with a message. No need to open GitHub.
- Notifications: the owner hears about a new request, and the maker about the answer. The owner can let handsDeveloper keep watching after the window is closed.
- Sending an app without write access now shows Pending until the owner has answered. Before, it said that the check had failed, although GitHub had only held it back.
- Sending a newer version takes the place of the one that waits, instead of making a second request. A request can also be taken back.

## 1.4.0
- Apps can play recordings: put an MP3 or WAV into the folder, then `sound`, `playsound`, `stopsound` and `soundpos`. They need hands OS 1.10.0 on the board. On an older board `sound` is `nil`, so an app can ask first.

## 1.3.0
- Update an app that is already in the store. Press Update on the app, drop the new folder or zip, and it takes the old one's place. No second app, no new name.
- New files with the name of one of your apps: handsDeveloper asks whether they are an update.
- The Store page shows whether this is a new app or an update, and you can switch.
- Name, description, colors and missing pictures come from the store, and the version goes up by itself.

## 1.2.0
- Share turns videos into the kind the board plays: MP4, MOV, MKV, WebM and nearly every other. Watch them in the new Videos app of hands OS 1.9.0.
- Photos from iPhones (HEIC), AVIF, JPEG XL and camera RAW files arrive as pictures the board can open.
- After an update the app opens again by itself.

## 1.1.0
- New: Share. Send songs, pictures and other files to a board on the same Wi-Fi. Needs hands OS 1.8.0 on the board.
- Better first steps in the starter game and the starter tool.

## 1.0.1
- Tests its own update before every release.
- The newest build of the board's engine.

## 1.0.0
- The first version. Start from a game or a tool, or bring your own folder, zip or .lua file.
- Play it on the board's own engine, at the speed of the board.
- Checks every requirement of the App Store and publishes with one button.
- Reads name, description, logo and screenshots from README.md.
- Keeps itself up to date.
