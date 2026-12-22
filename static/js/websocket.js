

class Connection {
  constructor() {
    const scheme = location.protocol === "https:" ? "wss:" : "ws:";
    this.socket = new WebSocket(`${scheme}//${location.host}/ws`);
    this.handlers = new Map();

    this.socket.addEventListener("message", event => {
      let message;

      try {
        message = JSON.parse(event.data);
      } catch {
        console.warn("Received invalid JSON");
        return;
      }

      if (typeof message.type !== "string") {
        console.warn("Unsupported message format");
        return;
      }
      this.handlers.get(message.type)?.forEach(handler => {
        handler(message);
      });
    });
  }

  on(type, callback) {
    if (!this.handlers.has(type)) {
      this.handlers.set(type, new Set());
    }

    this.handlers.get(type).add(callback);

    return () => this.handlers.get(type)?.delete(callback);
  }

  send(type, data = {}, extra = {}) {
    if (this.socket.readyState !== WebSocket.OPEN) {
      return false;
    }

    this.socket.send(JSON.stringify({
      type,
      data,
      ...extra
    }));

    return true;
  }
}

window.connection = new Connection();
