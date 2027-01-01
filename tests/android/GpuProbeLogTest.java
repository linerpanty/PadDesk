package com.pocketnt.app;

public final class GpuProbeLogTest {
    public static void main(String[] args) {
        GpuProbeLog shortLog = new GpuProbeLog();
        shortLog.add("gpu Example");
        shortLog.add("ok");
        assert shortLog.result(null).equals("gpu Example\nok");
        assert !shortLog.result("no exit status 1").endsWith("\nok");

        GpuProbeLog verbose = new GpuProbeLog();
        verbose.add("gpu Immortalis-G925");
        for (int i = 0; i < 500; i++) verbose.add("driver message " + i);
        verbose.add("[gpu] draws the older way");
        verbose.add("ok");
        String result = verbose.result(null);
        assert result.length() <= 4000;
        assert result.startsWith("gpu Immortalis-G925\n");
        assert result.endsWith("\n[gpu] draws the older way\nok");

        GpuProbeLog failed = new GpuProbeLog();
        failed.add("gpu Example");
        failed.add("x".repeat(9000));
        failed.add("no the picture is wrong");
        assert failed.result(null).endsWith("\nno the picture is wrong");
        assert failed.result(null).length() <= 4000;
    }
}
