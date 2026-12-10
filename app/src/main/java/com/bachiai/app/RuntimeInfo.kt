package com.bachiai.app
data class RuntimeInfo(
    val abiVersion: Int,
    val pageSizeBytes: Int,
    val cpuCoresOnline: Int,
    val isArm64: Boolean,
    val hasNeon: Boolean,
    val hasSdot: Boolean,
    val engineVersion: String
)
