const { contextBridge, ipcRenderer, webUtils } = require('electron')
const ask = (c, ...a) => ipcRenderer.invoke(c, ...a).then(r => { if (r && r.__error) throw Error(r.__error); return r })
contextBridge.exposeInMainWorld('hands', { ask, on: (c, f) => ipcRenderer.on(c, (_, ...a) => f(...a)), pathOf: f => webUtils.getPathForFile(f) })
