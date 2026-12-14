# coreboot documentation guidelines

> Documentation is like sex: when it is good, it is very, very good;
> and when it is bad, it is better than nothing.

That said please always try to write documentation! One problem in the
firmware development is the missing documentation. In this document
you will get a brief introduction how to write, submit and publish
documentation to coreboot.

## Preparations

coreboot uses [Sphinx] documentation tool. We prefer the markdown format
over reStructuredText so only embedded ReST is supported. Checkout the
[Markdown Guide] for more information.

### Option 1: Use the docker image

The easiest way to build the documentation is using a docker image.
To build the image run the following in the base directory:

	make -C util/docker/ doc.coreboot.org

To build the documentation:

	make -C util/docker docker-build-docs

To have the documentation build and served over a web server live run:

	make -C util/docker docker-livehtml-docs

On the host machine, open a browser to the address <http://0.0.0.0:8000>.

### Option 2: Install Sphinx

Please follow this official [guide] to install sphinx. You will also need
myst-parser for sphinx to be able to handle markdown documentation.

Since some Linux distributions don't package every needed sphinx extension,
the installation via pip in a venv is recommended. You'll need these python3
modules:

* sphinx
* myst-parser
* sphinx-rtd-theme

The following combination of versions has been tested: sphinx 8.1.3,
myst-parser 4.0.0, and sphinx-rtd-theme 2.0.0.

Now change into the `Documentation` folder in the coreboot directory and run
this command in there

	make

If no error occurs, you can find the generated HTML documentation in
`Documentation/_build/html` now.

### Optional

Install [sphinx-autobuild] for rebuilding markdown/rst sources on the fly!

## Basic and simple rules

The following rules should be followed in order to get it at least reviewed
on [review.coreboot.org].

Documentation:

1.  Must be written in **markdown** with **embedded reStructuredText**
    format.
2.  Must be written in **English**.
3.  Must be placed into **Documentation/** directory subfolder.
4.  Should follow the same directory structure as **src/** when practical.
5.  Must be referenced from within other markdown files
6.  The commit must follow the [Gerrit Guidelines].
7.  Must have all **lowercase filenames**.
8.  Running text should have a visible width of about **72 chars**.
9.  Should not **duplicate** documentation, but reference it instead.
10.  Must not include the same picture in multiple markdown files.
11.  Images should be kept small. They should be under 700px in width, as
     the current theme doesn't allow bigger images.
12.  Shouldn't cover implementation details; for details, the code is the
     reference.

## Markdown and Tables

Markdown tables are supported:

    | Header 1   | Header 2  | Header 3  |
    |------------|-----------|-----------|
    | body row 1 | column 2  | column 3  |
    | body row 2 | column 2  | column 3  |

Tables can also be written using embedded reStructured Text, which provides
additional features like the ability to merge cells:

    ```{eval-rst}
    +------------+------------+-----------+
    | Header 1   | Header 2   | Header 3  |
    +============+============+===========+
    | body row 1 | column 2   | column 3  |
    +------------+------------+-----------+
    | body row 2 | Cells may span columns.|
    +------------+------------+-----------+
    | body row 3 | Cells may  | - Cells   |
    +------------+ span rows. | - contain |
    | body row 4 |            | - blocks. |
    +------------+------------+-----------+
    ``` #just a code block is enough

## TocTree

To make sure that all documents are included into the final documentation, you
must reference each document from at least one *toctree*. The *toctree* must
only reference files in the same folder or in subfolders !
To create a toctree, you must use the following syntax to invoke the
Sphinx toctree directive:

**Example toctree:**

    ```{toctree}
    :maxdepth: 1

    Chapter 1 <chapter1.md>
    Chapter 2 <chapter2.md>
    Subchapter <sub/index.md>
    ```

References in regular text aren't considered as *toctree* .

If you do only reference the document, but do not include it in any toctree,
you'll see the following warning:
**WARNING: document isn't included in any toctree**

## CSV

You can import CSV files and let sphinx automatically convert them to human
readable tables, using the following reStructuredText snipped:

    ```{eval-rst}
    .. csv-table::
       :header: "Key", "Value"
       :file: keyvalues.csv
    ```

Of course this can only be done from a markdown file that is included in the
TOC tree.

## Documentation licenses

Files under `Documentation/` are licensed under `CC-BY-4.0` (see the
[Documentation License]).

For documentation files outside `Documentation/` (such as `README.md`
or `description.md` under `util/` or `src/`), **`CC-BY-4.0` is
recommended** so that the text can be freely reused in `Documentation/`
(for example, `util/*/description.md` files are copied into
`Documentation/util.md`).

Other licenses in `LICENSES/` that are compatible with `CC-BY-4.0`
(meaning their text can be incorporated into `CC-BY-4.0` documentation
while preserving required notices) include:

* `CC-PDDC` (public domain dedication)
* Permissive licenses such as `BSD-2-Clause`, `BSD-3-Clause`, `MIT`,
  `ISC`, and `Apache-2.0`

**Do not use GPL (or other copyleft / ShareAlike licenses such as
`GPL-*`, `LGPL-*`, or `CC-BY-SA-*`) for documentation:**

* GPL is designed for software rather than prose, so its source and
  distribution terms are awkward for documentation.
* Copyleft and ShareAlike licenses are not compatible with `CC-BY-4.0`,
  so text under those licenses cannot be copied or merged into
  `Documentation/`.

## SPDX license headers

SPDX headers are not needed in Markdown files under `Documentation/`,
because Sphinx automatically adds the `CC-BY-4.0` copyright notice from
`Documentation/conf.py` to every page when generating the HTML
documentation.

However, Markdown files outside `Documentation/` (such as in `util/`,
`src/`, or other directories) are not built with that copyright footer,
so adding an SPDX header there is appropriate (though still optional,
as `.md` files are excluded from `util/lint/lint-000-license-headers`).

When adding an SPDX header to a Markdown file, place it in an HTML
comment at the top of the file, followed by a blank line:

    <!-- SPDX-License-Identifier: CC-BY-4.0 -->

(Use the license identifier appropriate for the file.)

HTML comments are preferred over alternatives because:

* They are standard CommonMark and are hidden by Sphinx/MyST, web
  viewers (GitHub, Gitiles, Gerrit), and local Markdown previewers.
  MyST `%` comments render as literal text outside Sphinx, and
  link-reference tricks like `[//]: # (...)` are non-standard.
* They are the standard format expected by REUSE and automated license
  scanners, as well as coreboot helper scripts like
  `util/util_readme/util_readme.sh`.

[sphinx-autobuild]: https://github.com/sphinx-doc/sphinx-autobuild
[guide]: https://www.sphinx-doc.org/en/master/usage/installation.html
[Sphinx]: https://www.sphinx-doc.org/en/master/
[Markdown Guide]: https://www.markdownguide.org/
[Gerrit Guidelines]: ../contributing/gerrit_guidelines.md
[Documentation License]: ../documentation_license.md
[review.coreboot.org]: https://review.coreboot.org
