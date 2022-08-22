# -*- coding: utf-8 -*-
"""
Created on Fri Oct 15 13:16:43 2021

@author: Nebojsa.Vojinovic
"""
# This allows you to connect to the Workspace you've previously deployed in Azure.
# Be sure to fill in the settings below which can be retrieved by running 'az quantum workspace show' in the terminal.
from azure.quantum import Workspace

# Copy the settings for nebojsa.vojinovic@ca.ey.com Azure workspace below
""" 
workspace = Workspace (
  subscription_id = "***REMOVED***",
  resource_group = "d5o2",
  name = "d5o2",
  location = "eastus"
)
"""

# Copy the settings for nebojsa@nand5.onmicrosoft.com Azure workspace below
workspace = Workspace (
  subscription_id = "***REMOVED***",
  resource_group = "d5o",
  name = "d5oWS",
  location = "eastus"
)
