// serve 模式的父进程监控：父进程退出后主动结束自己，避免成为孤儿进程。
// 原生实现见 native/parent_watch.c，由各平台的构建脚本通过 FFI 链接。

// 返回 1 表示父进程已经退出，返回 0 表示仍存活或无需监控
declare function easyVueParentGone(): number;

// 轮询间隔 30 秒，系统调用开销可以忽略
const PARENT_WATCH_INTERVAL_MS = 30 * 1000;

export function watchParentProcess(): void {
    // 启动时先初始化并立即检查一次，之后定时检查
    if (easyVueParentGone()) process.exit(0);
    setInterval(() => {
        if (easyVueParentGone()) process.exit(0);
    }, PARENT_WATCH_INTERVAL_MS);
}
