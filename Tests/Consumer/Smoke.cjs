const { chromium } = require('playwright-core');

async function run() {
    const browser = await chromium.launch({ channel: 'chrome', headless: true });
    try {
        const page = await browser.newPage();
        page.on('console', message => console.log(message.text()));
        page.on('pageerror', error => console.error(error));
        await page.goto('http://127.0.0.1:8765/ourpaint_consumer.html');
        await page.waitForFunction(() => document.documentElement.dataset.ourpaint === 'ready', null, { timeout: 60000 });
    } finally {
        await browser.close();
    }
}

run().catch(error => {
    console.error(error);
    process.exitCode = 1;
});
