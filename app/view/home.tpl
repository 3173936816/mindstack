<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <link rel="icon" href="/favicon.ico" type="image/x-icon">
    <title>{{name}}</title>
    <style>
        :root {
            color-scheme: dark;
        }
        * {
            box-sizing: border-box;
        }
        body {
            margin: 0;
            min-height: 100vh;
            display: flex;
            align-items: center;
            justify-content: center;
            padding: 24px;
            background:
                radial-gradient(800px 500px at 20% 0%, rgba(124, 156, 255, 0.2), transparent 60%),
                radial-gradient(700px 500px at 100% 100%, rgba(94, 234, 212, 0.12), transparent 55%),
                #070b12;
            color: #e6edf3;
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
            overflow: hidden;
        }
        main {
            text-align: center;
            animation: rise 0.8s ease-out both;
        }
        h1 {
            margin: 0;
            font-size: clamp(48px, 10vw, 88px);
            font-weight: 700;
            letter-spacing: -0.04em;
            line-height: 1;
            background: linear-gradient(135deg, #ffffff 10%, #a5c8ff 55%, #6ee7d8 100%);
            -webkit-background-clip: text;
            background-clip: text;
            color: transparent;
        }
        p {
            margin: 18px 0 0;
            color: #8b949e;
            font-size: 16px;
            letter-spacing: 0.12em;
        }
        small {
            display: block;
            margin-top: 14px;
            color: #59606b;
            font-size: 12px;
            letter-spacing: 0.08em;
        }
        @keyframes rise {
            from {
                opacity: 0;
                transform: translateY(12px);
            }
            to {
                opacity: 1;
                transform: translateY(0);
            }
        }
    </style>
</head>
<body>
    <main>
        <h1>{{name}}</h1>
        <p>{{subtitle}}</p>
        <small>v{{version}}</small>
    </main>
</body>
</html>
