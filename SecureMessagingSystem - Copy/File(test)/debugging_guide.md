# Debugging Guide

## Problem 1: Sender Backend Won't Start

**Symptoms:**
- "Failed to bind port" error
- Port 8081 already in use

**Solution:**
```powershell
# Find process using port 8081
netstat -ano | findstr :8081

# Kill the process (replace PID with actual number)
taskkill /PID 12345 /F

# Or change port in constants.h
const int SENDER_HTTP_PORT = 8083;  // Use different port