# sysfetch

Yumnei's neofetch: prints the Yumnei ASCII logo beside system information
(user/host, OS version, uptime, installed package count, shell, resolution,
CPU model, memory, disk size, and network status from `/sys`).

Install with:

```
raex ypt ins sysfetch.ypkg
sysfetch
```

Source lives in the Yumnei OS repository (`user/cmd.c`, `CMD_sysfetch`);
this recipe ships the compiled `exf/sysfetch.yex` payload.
