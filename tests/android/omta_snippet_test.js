// Exercise the bundled keyboard and the Windows adapter without a WebView.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.join(__dirname, '../../app/res/raw/omta.html'), 'utf8');
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(match => match[1]);
const events = [];
const context = vm.createContext({
    window: {},
    Phone: { text: s => events.push(s), press: (key, mask) => events.push([key, mask]) }
});
vm.runInContext(scripts.find(s => s.includes('class SoftKeyboard')), context);
const adapter = scripts.find(s => s.includes('function send(seq)'));
vm.runInContext(adapter.slice(adapter.indexOf('function send(seq)'), adapter.indexOf('const dock =')), context);
const kb = Object.create(context.window.__omtSoftKeyboard.SoftKeyboard.prototype);
kb.host = { canSend: () => true, send: context.send };
kb.toggleSnippetPanel = () => {};

function check(content, confirm, expected) {
    events.length = 0;
    kb._loadSnippets = () => [{ id: 1, content }];
    let prompts = 0;
    context.window.confirm = message => {
        assert.equal(events.length, 0);
        assert.ok(message.includes(content.replace(/[\r\n]+$/, '')));
        if (context.navigator) assert.ok(message.includes('コマンド'));
        prompts++;
        return confirm;
    };
    kb.sendSnippet(1);
    assert.equal(prompts, confirm == null ? 0 : 1);
    assert.deepEqual(events, expected);
}
const enter = [13, 0];
check('6*7', null, ['6*7']);
check('clear\n', null, ['clear']);
check('one\r\n\r\n', null, ['one']);
check('\n', null, []);
check('one\ntwo', false, []);
check('one\ntwo', true, ['one', enter, 'two']);
context.navigator = { language: 'ja-JP' };
check('甲😀\r\n乙\r\n', true, ['甲😀', enter, '乙']);
check('A\rB\n\nC', true, ['A', enter, 'B', enter, enter, 'C']);
check('\x1b[A', null, [[38, 0]]);

// Exercise the actual editor. Backslashes must never become control keys.
const fields = { spLabel: {}, spContent: { focus() {} }, spForm: {} };
context.document = { getElementById: id => fields[id] };
kb._openLibraryEditor = kb.cancelSnippetForm = kb._renderSnippets = () => {};
let saved = [];
kb._loadSnippets = () => saved;
kb._saveSnippets = all => { saved = all; };
for (const path of ['C:\\new\\temp\\example', 'C:\\tools\\net', '\\\\server\\name\\test']) {
    kb.startAddSnippet();
    fields.spLabel.value = 'path';
    fields.spContent.value = path;
    kb.saveSnippet();
    const id = saved.length;
    kb.startEditSnippet(id);
    assert.equal(fields.spContent.value, path);
    kb.saveSnippet();
    events.length = 0;
    context.window.confirm = () => assert.fail('path treated as a command sequence');
    kb.sendSnippet(id);
    assert.deepEqual(events, [path]);
}
kb.startAddSnippet();
fields.spLabel.value = 'buttons';
fields.spContent.selectionStart = fields.spContent.selectionEnd = 0;
for (const key of ['\n', '\t', '\x1b']) kb.insertSnippetChar(key);
kb.saveSnippet();
kb.startEditSnippet(saved.length);
assert.equal(fields.spContent.value, '\n\t\x1b');
