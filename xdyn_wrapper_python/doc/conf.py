import xdyn

project = "xdyn"
author = "SIREHNA & Naval Group"
copyright = "2015-2022, SIREHNA & Naval Group; 2023-%Y, Naval Group"
version = release = xdyn.__version__
language = "en"

extensions = [
    "sphinx.ext.autodoc",
    "sphinx.ext.doctest",
    "sphinx.ext.intersphinx",
    "sphinx.ext.todo",
    "sphinx.ext.autosummary",
    "sphinx_autopackagesummary",
    "myst_parser",
]
templates_path = ["_templates"]
html_theme = "alabaster"

autosummary_generate = True
autoclass_content = "class"
intersphinx_mapping = {"python": ("https://docs.python.org/3", None)}
todo_include_todos = True
