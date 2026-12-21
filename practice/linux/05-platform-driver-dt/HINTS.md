# Hints: Linux 05: platform driver and device tree

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1**: The kernel compares this string with the one in the node, character by character. The node is at the top of the file.
- **TODO 2, 3, 4 (probe)**: The function names start with `device_property_read_`, followed by the type. They return 0 on success. For the required one, `dev_err_probe()` logs and returns the error in one call. Which placeholder lines in `probe()` can go when you are done?

## Steps (nearly the answer)

<details>
<summary>TODO 1</summary>

```text
TODO 1: the compatible string of the node (see the top of the file).
```

</details>

<details>
<summary>TODO 2, 3, 4 (probe)</summary>

```text
TODO 2: read "practice,greeting" with device_property_read_string().
        If it fails, refuse to bind:
            return dev_err_probe(dev, ret, "missing practice,greeting\n");
TODO 3: read "practice,repeat" with device_property_read_u32().
        If it fails, log that and use 1.
TODO 4: log the greeting min(repeat, MAX_REPEAT) times with dev_info().
```

</details>
