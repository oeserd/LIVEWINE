import fs from "node:fs";

const endpoint = process.argv[2] ?? "http://127.0.0.1:9222";
const screenshotPath = process.argv[3] ?? "logs/learn-view-devtools.png";

function timeout(promise, milliseconds, label) {
    let timer;
    const deadline = new Promise((_, reject) => {
        timer = setTimeout(() => reject(new Error(`${label} timed out after ${milliseconds}ms`)), milliseconds);
    });

    return Promise.race([promise, deadline]).finally(() => clearTimeout(timer));
}

const targets = await timeout(fetch(`${endpoint}/json/list`).then(response => response.json()), 3000, "target lookup");
const target = targets.find(candidate => candidate.type === "page");

if (!target)
    throw new Error("WebView page target was not found");

const socket = new WebSocket(target.webSocketDebuggerUrl);
await timeout(new Promise((resolve, reject) => {
    socket.addEventListener("open", resolve, {once: true});
    socket.addEventListener("error", () => reject(new Error("DevTools WebSocket failed")), {once: true});
}), 3000, "WebSocket connection");

let nextId = 1;
const pending = new Map();

socket.addEventListener("message", event => {
    const message = JSON.parse(event.data);
    const request = pending.get(message.id);

    if (!request)
        return;

    pending.delete(message.id);
    if (message.error)
        request.reject(new Error(JSON.stringify(message.error)));
    else
        request.resolve(message.result);
});

function call(method, params = {}) {
    return new Promise((resolve, reject) => {
        const id = nextId++;
        pending.set(id, {resolve, reject});
        socket.send(JSON.stringify({id, method, params}));
    });
}

const expression = `JSON.stringify({
    readyState: document.readyState,
    title: document.title,
    url: location.href,
    innerText: document.body?.innerText.slice(0, 1200),
    textContent: document.body?.textContent.slice(0, 1200),
    headings: [...document.querySelectorAll("h1, h2, h3")].slice(0, 12).map(element => element.textContent),
    images: document.images.length,
    htmlLength: document.documentElement?.outerHTML.length,
    viewport: {width: innerWidth, height: innerHeight, devicePixelRatio},
    bodyRect: document.body?.getBoundingClientRect().toJSON(),
    visibility: document.visibilityState
})`;

try {
    const evaluation = await timeout(call("Runtime.evaluate", {
        expression,
        returnByValue: true,
    }), 8000, "renderer evaluation");
    console.log(evaluation.result?.value ?? JSON.stringify(evaluation));

    const screenshot = await timeout(call("Page.captureScreenshot", {
        format: "png",
        fromSurface: true,
    }), 15000, "screenshot capture");
    fs.writeFileSync(screenshotPath, Buffer.from(screenshot.data, "base64"));
    console.log(`screenshot=${screenshotPath} bytes=${fs.statSync(screenshotPath).size}`);
} finally {
    socket.close();
}
